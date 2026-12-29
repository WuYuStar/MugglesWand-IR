/*
    ICM42670P六轴传感器功能实现
*/
#include "HAL.h"
#include "HAL_ICM42670P.h"
#include "Config.h"
#include "Model/gesture_buffer.h"
#include <math.h>
#include <atomic>
#include "Service/AP.h"
#include "Service/EventBus.h"
#include "HAL/WS2812_Animation/AnimStatus.hpp"

// 创建 ICM42670 实例（LSB 地址 = 0）
ICM42670 IMU(Wire, 0, 400000);
volatile int8_t imu_data_mux = -1; // 1表示数据用于实时输出, 2表示数据压入推理缓冲区, -1表示imu未启动
TaskHandle_t icm42670p_task_handle = NULL;
QueueHandle_t icm42670p_queue = NULL;
SemaphoreHandle_t imu_sem = NULL;
QueueSetHandle_t imu_queue_set = NULL;
static std::atomic<uint32_t> sampleCount{0},lastSampleMs{0},recoveries{0};
enum class SleepPreparation { Idle, Pending, Ready, Failed, Cancelled };
static std::atomic<SleepPreparation> sleepPreparation{SleepPreparation::Idle};
static uint32_t lastRestartMs=0,imuGeneration=0;
static int8_t requestedMux = -1; // Retained across failed starts so the IMU task can retry.
static std::atomic<bool> sampling{false};

// ======================== 有效手势状态机 ========================
// 状态定义
typedef enum
{
    STATE_INIT = 0,           // 初始状态，寻找静止起点
    STATE_STILL_DETECTED = 1, // 已检测到连续20个点静止
    STATE_MOTION_START = 2,   // 运动开始，监测峰值特征
    STATE_VALID_GESTURE = 3,  // 已检测到有效峰值特征，等待收尾静止
    STATE_SUCCESS = 4         // 成功识别手势，返回状态4后重回0
} GestureState;

static int8_t current_sta = -1; // 当前状态机状态

// 阈值定义
#define THRESHOLD_STILL 0.5f     // 静止状态的“0附近”阈值
#define THRESHOLD_MOTION 2.0f    // 运动触发阈值
#define THRESHOLD_PEAK_POS 2.0f  // 正峰值有效阈值
#define THRESHOLD_PEAK_NEG -2.0f // 负峰值有效阈值

// 辅助结构体：用于记录峰值
typedef struct
{
    float val;
    int index;
} Peak;

// 状态机函数：输入当前点的gx, gy，返回当前状态, 若检测到过去100点是有效手势, 则返回一帧状态4
int8_t detect_valid_gesture(float gx, float gy, bool reset=false)
{
    // 状态机内部状态及计数器
    static int8_t state = STATE_INIT;

    // 各状态所需的计数器
    static int still_cnt = 0;    // 状态0和状态3用的静止计数器
    static int p2_point_cnt = 0; // 状态2观察的点数计数器
    static int p3_point_cnt = 0; // 状态3观察的点数计数器

    // 状态2用于峰值检测的辅助变量
    static float last_gx = 0.0f, last_gy = 0.0f;
    static float trend_gx = 0, trend_gy = 0; // 1表示上升，-1表示下降，0表示未知

    // 峰值记录（这里简化逻辑：合并考虑或单独考虑。手势识别通常两轴都会出现波峰，这里以两轴各自检测为例）
    // 为了满足“相邻正负峰值”的检测，我们需要记录历史峰值
    static Peak peaks_x[20];
    static int peak_cnt_x = 0;
    static Peak peaks_y[20];
    static int peak_cnt_y = 0;

    if(reset){
        state=STATE_INIT;still_cnt=p2_point_cnt=p3_point_cnt=peak_cnt_x=peak_cnt_y=0;
        last_gx=last_gy=trend_gx=trend_gy=0;return STATE_INIT;
    }

    switch (state)
    {

    case STATE_INIT:
    { // ------ 状态 0：寻找起始静止状态 ------
        if (fabsf(gx) < THRESHOLD_STILL && fabsf(gy) < THRESHOLD_STILL)
        {
            still_cnt++;
            if (still_cnt >= 20)
            {
                state = STATE_STILL_DETECTED; // 进入状态 1
                // 准备进入状态2的初始化
                last_gx = gx;
                last_gy = gy;
                trend_gx = 0;
                trend_gy = 0;
            }
        }
        else
        {
            still_cnt = 0; // 必须是连续20个点
        }
        return state;
    }

    case STATE_STILL_DETECTED:
    { // ------ 状态 1：静止完成，等待触发 ------
        if (fabsf(gx) > THRESHOLD_MOTION || fabsf(gy) > THRESHOLD_MOTION)
        {
            state = STATE_MOTION_START; // 进入状态 2
            p2_point_cnt = 0;
            peak_cnt_x = 0;
            peak_cnt_y = 0;
            last_gx = gx;
            last_gy = gy;
        }
        return state;
    }

    case STATE_MOTION_START:
    { // ------ 状态 2：波形峰值特征检测 ------
        p2_point_cnt++;
        if (p2_point_cnt > 90)
        {
            state = STATE_INIT; // 超时未匹配，回0
            still_cnt = 0;
            return STATE_INIT;
        }

        // 如果特征没等到，先等到静止了，则直接退回状态1
        if (fabsf(gx) < THRESHOLD_STILL && fabsf(gy) < THRESHOLD_STILL)
        {
            still_cnt++;
            if (still_cnt >= 20)
            {
                state = STATE_STILL_DETECTED; // 进入状态 1
                // 准备进入状态2的初始化
                last_gx = gx;
                last_gy = gy;
                trend_gx = 0;
                trend_gy = 0;
            }
        }
        else
        {
            still_cnt = 0; // 必须是连续20个点
        }

        // --- 简单的实时峰值提取算法 ---
        // X轴峰值检测
        if (gx > last_gx)
        {
            if (trend_gx < 0 && last_gx < 0)
            {
                // 从下降转为上升 -> 发现了负峰值（波谷）
                if (peak_cnt_x < 20)
                    peaks_x[peak_cnt_x++] = (Peak){last_gx, p2_point_cnt};
            }
            trend_gx = 1; // 上升沿
        }
        else if (gx < last_gx)
        {
            if (trend_gx > 0 && last_gx > 0)
            {
                // 从上升转为下降 -> 发现了正峰值（波峰）
                if (peak_cnt_x < 20)
                    peaks_x[peak_cnt_x++] = (Peak){last_gx, p2_point_cnt};
            }
            trend_gx = -1; // 下降沿
        }
        last_gx = gx;

        // Y轴峰值检测
        if (gy > last_gy)
        {
            if (trend_gy < 0 && last_gy < 0)
            {
                if (peak_cnt_y < 20)
                    peaks_y[peak_cnt_y++] = (Peak){last_gy, p2_point_cnt};
            }
            trend_gy = 1;
        }
        else if (gy < last_gy)
        {
            if (trend_gy > 0 && last_gy > 0)
            {
                if (peak_cnt_y < 20)
                    peaks_y[peak_cnt_y++] = (Peak){last_gy, p2_point_cnt};
            }
            trend_gy = -1;
        }
        last_gy = gy;

        // --- 检查是否满足“至少两组相邻且超过阈值的正负峰值” ---
        // 这里判断标准：在已捕获的峰值序列中，是否存在相邻的(正, 负)或(负, 正)都满足阈值
        int valid_pairs = 0;

        // 检查X轴
        for (int i = 0; i < peak_cnt_x - 1; i++)
        {
            float v1 = peaks_x[i].val;
            float v2 = peaks_x[i + 1].val;
            if ((v1 >= THRESHOLD_PEAK_POS && v2 <= THRESHOLD_PEAK_NEG) ||
                (v1 <= THRESHOLD_PEAK_NEG && v2 >= THRESHOLD_PEAK_POS))
            {
                valid_pairs++;
            }
        }
        // 检查Y轴
        for (int i = 0; i < peak_cnt_y - 1; i++)
        {
            float v1 = peaks_y[i].val;
            float v2 = peaks_y[i + 1].val;
            if ((v1 >= THRESHOLD_PEAK_POS && v2 <= THRESHOLD_PEAK_NEG) ||
                (v1 <= THRESHOLD_PEAK_NEG && v2 >= THRESHOLD_PEAK_POS))
            {
                valid_pairs++;
            }
        }

        // 如果总共监测到至少两组有效相邻峰值, 且这两组峰值出现时已经有15个点以上（防止瞬间的高频振动触发手势）
        if (valid_pairs >= 2)
        {
            if (p2_point_cnt >= 13)
            {
                state = STATE_VALID_GESTURE; // 进入状态 3
                p3_point_cnt = p2_point_cnt; // 从状态2的点数继续计数
                still_cnt = 0;               // 重置状态3要用的静止计数器
            }
            else
            {
                state = STATE_INIT; // 虽然峰值特征满足但过早了，回0重新来过
                still_cnt = 0;
                return STATE_INIT;
            }
        }

        return state;
    }

    case STATE_VALID_GESTURE:
    { // ------ 状态 3：收尾静止检测 ------
        p3_point_cnt++;

        if (fabsf(gx) < THRESHOLD_STILL && fabsf(gy) < THRESHOLD_STILL)
        {
            still_cnt++;
            if (still_cnt >= 10)
            {
                // 成功识别手势！跳转到状态4，但根据需求，状态4执行完后要立刻回到状态0
                // 为了让调用者能看到状态4，我们先返回4，下一次调用时或者直接在此处重置。
                // 严格按照“返回状态4，然后回到状态0”：
                state = STATE_INIT;
                still_cnt = 0;
                return STATE_SUCCESS; // 返回 4
            }
        }
        else
        {
            still_cnt = 0; // 必须是连续的10个点
        }

        // 如果到了100点还没有静止，则判定不是有效手势
        if (p3_point_cnt >= 100)
        {
            state = STATE_INIT;
            still_cnt = 0;
            return STATE_INIT; // 返回 0
        }

        return state;
    }

    default:
        state = STATE_INIT;
        return STATE_INIT;
    }
}

// ======================== 姿态解算，角速度映射 ========================
// 互补滤波与对齐算法参数定义
#define HALF_DT 0.005f // 100Hz 采样率下，半个采样周期（5ms）
#define KP 2.0f        // 加速度计反馈增益
#define KI 0.005f      // 陀螺仪积分误差增益

// 姿态四元数
static float q0 = 1.0f, q1 = 0.0f, q2 = 0.0f, q3 = 0.0f;
static float exInt = 0.0f, eyInt = 0.0f, ezInt = 0.0f;

// ======================== 启动初始姿态对齐 ========================
// 启动/唤醒后等待连续 5 帧静止窗口（100Hz 下约 50ms），用加速度计测得的重力方向
// 一步完成倾斜对齐并清零积分项，消除 1~3 秒 Mahony 收敛期。
#define ALIGN_ACCEL_TOL_G 0.15f
#define ALIGN_STILL_SAMPLES 5
static bool imu_align_pending = true;
static uint8_t imu_align_still_cnt = 0;

static void alignAttitudeFromAccel(float ax, float ay, float az)
{
    const float mag2 = ax * ax + ay * ay + az * az;
    if (!isfinite(mag2) || mag2 < 1e-12f) return;
    float inv_norm = 1.0f / sqrtf(mag2);
    ax *= inv_norm;
    ay *= inv_norm;
    az *= inv_norm;

    float s = sqrtf(ax * ax + ay * ay);
    if (s > 1e-3f)
    {
        float half = 0.5f * atan2f(s, az);
        float k = sinf(half) / s;
        q0 = cosf(half);
        q1 = ay * k;
        q2 = -ax * k;
        q3 = 0.0f;
    }
    else if (az < 0.0f)
    {
        q0 = 0.0f;
        q1 = 1.0f;
        q2 = 0.0f;
        q3 = 0.0f;
    }
    else
    {
        q0 = 1.0f;
        q1 = 0.0f;
        q2 = 0.0f;
        q3 = 0.0f;
    }

    exInt = 0.0f;
    eyInt = 0.0f;
    ezInt = 0.0f;
}

static void tryAlignAttitude(float ax, float ay, float az, float gx, float gy, float gz)
{
    float accel_mag = sqrtf(ax * ax + ay * ay + az * az);
    bool still = isfinite(accel_mag) &&
                 fabsf(accel_mag - 1.0f) < ALIGN_ACCEL_TOL_G &&
                 fabsf(gx) < THRESHOLD_STILL &&
                 fabsf(gy) < THRESHOLD_STILL &&
                 fabsf(gz) < THRESHOLD_STILL;

    if (!still)
    {
        imu_align_still_cnt = 0;
        return;
    }

    if (++imu_align_still_cnt < ALIGN_STILL_SAMPLES)
        return;

    alignAttitudeFromAccel(ax, ay, az);
    imu_align_pending = false;
    imu_align_still_cnt = 0;
}

static void resetAttitude()
{
    q0 = 1.0f;
    q1 = 0.0f;
    q2 = 0.0f;
    q3 = 0.0f;
    exInt = 0.0f;
    eyInt = 0.0f;
    ezInt = 0.0f;
    imu_align_pending = true;
    imu_align_still_cnt = 0;
}

void event_cb(inv_imu_sensor_event_t *evt)
{
    ICM42670::IMU_PhysicalData_t Data;
    IMU.convertToPhysical(evt, Data);

    if (IMU.isAccelDataValid(evt) && IMU.isGyroDataValid(evt))
    {
        // 原始加速度 (单位 g)，供重力剔除等用途（ax/ay/az 随后会被归一化覆写）
        float ax_raw = Data.Ax;
        float az_raw = Data.Az;

        float ax = Data.Ax;
        float ay = Data.Ay;
        float az = Data.Az;

        float gx_raw = Data.Gx;
        float gy_raw = Data.Gy;
        float gz_raw = Data.Gz;

        // 用于四元数更新的临时变量
        float gx = gx_raw;
        float gy = gy_raw;
        float gz = gz_raw;

        // 1.Mahony 互补滤波实时更新姿态四元数 (保持对重力方向的追踪)
        const float acceleration=ax*ax+ay*ay+az*az;
        if(!isfinite(acceleration)||acceleration<1e-12f||!isfinite(gx)||!isfinite(gy)||!isfinite(gz))return;
        if (imu_align_pending)
            tryAlignAttitude(ax, ay, az, gx_raw, gy_raw, gz_raw);
        float norm = 1.0f / sqrtf(acceleration);
        ax *= norm;
        ay *= norm;
        az *= norm;

        // 当前估计的重力向量在 IMU 坐标系下的分量 [vx, vy, vz]
        float vx = 2.0f * (q1 * q3 - q0 * q2);
        float vy = 2.0f * (q0 * q1 + q2 * q3);
        float vz = q0 * q0 - q1 * q1 - q2 * q2 + q3 * q3;

        // 互补滤波误差校正
        float ex = (ay * vz - az * vy);
        float ey = (az * vx - ax * vz);
        float ez = (ax * vy - ay * vx);

        exInt += ex * KI;
        eyInt += ey * KI;
        ezInt += ez * KI;

        gx += KP * ex + exInt;
        gy += KP * ey + eyInt;
        gz += KP * ez + ezInt;

        // 四元数更新
        float q0L = q0, q1L = q1, q2L = q2, q3L = q3;
        q0 += (-q1L * gx - q2L * gy - q3L * gz) * HALF_DT;
        q1 += (q0L * gx + q2L * gz - q3L * gy) * HALF_DT;
        q2 += (q0L * gy - q1L * gz + q3L * gx) * HALF_DT;
        q3 += (q0L * gz + q1L * gy - q2L * gx) * HALF_DT;

        const float quaternion=q0*q0+q1*q1+q2*q2+q3*q3;
        if(!isfinite(quaternion)||quaternion<1e-12f){resetAttitude();return;}
        norm=1.0f/sqrtf(quaternion);
        q0 *= norm;
        q1 *= norm;
        q2 *= norm;
        q3 *= norm;

        // 2.时刻刷新的动态重力投影
        float valid_gx = gx_raw;
        float valid_gz = gz_raw;
        float corrected_angle_deg = 0.0f; // 用于观测的修正角度

        // vx, vz 是重力在 X-Z 平面的投影
        float mag = sqrtf(vx * vx + vz * vz);

        if (mag > 0.001f)
        {
            // 使用 atan2f 明确计算出当前芯片 X 轴与重力投影方向的绝对夹角（弧度）
            // MEMS 加速度计静止时测得的是“向上支撑力”（比阻力），而非指向地心的重力。
            // 此处将 vz 和 vx 取反传入 atan2f，可将“支撑力向量”转换为“真实重力向量”，
            // 消除 180° 的相位偏差，并使旋转后的 valid_gx / valid_gz 完全符合右手定则。
            float current_theta = atan2f(-vz, -vx);

            // 实时计算修正角度（使用 ESP32 默认自带的 RAD_TO_DEG 宏转为角度制）
            corrected_angle_deg = current_theta * RAD_TO_DEG;

            // 计算旋转矩阵的三角函数
            float cos_t = cosf(current_theta);
            float sin_t = sinf(current_theta);

            // 2D 旋转矩阵对齐：将未受滤波污染的干净角速度对齐到动态重力基准线
            valid_gx = gx_raw * cos_t + gz_raw * sin_t;
            valid_gz = -gx_raw * sin_t + gz_raw * cos_t;
        }

        if(!isfinite(valid_gx)||!isfinite(valid_gz))return;
        lastSampleMs=millis();++sampleCount;sampling.store(true);
        current_sta = detect_valid_gesture(valid_gx, valid_gz); // 实时判断前100个点是否为有效数据

        static int8_t last_sta = -1; // 记录上一次的状态
        static int8_t last_mux = -1; // 记录上一次的 mux 模式
        // 只有当状态或模式发生改变时，才发布事件
        if (current_sta != last_sta || imu_data_mux != last_mux)
        {
            last_sta = current_sta;
            last_mux = imu_data_mux;

            EventBus::publish(EVENT_IMU_STATUS_CHANGED, current_sta, imu_data_mux);
        }

        switch (imu_data_mux)
        {
        case 1:
            // 实时输出模式，保持原样输出
            DualSerial.printf("%f,%f,%d\n", valid_gx, valid_gz, current_sta);
            break;
        case 2:
            // 压入神经网络推理缓冲区
            addSample(valid_gx, valid_gz, current_sta >= 4 ? 1 : 0);
            break;
        case 3:
            // 模拟鼠标模式：通过 EventBus 将 valid_gx/valid_gz 发送给 APP 层
            EventBus::publish(EVENT_IMU_DATA_UPDATED, valid_gx, valid_gz,imuGeneration);
            break;
        case 4:
            // 模拟旋钮模式
            EventBus::publish(EVENT_IMU_DATA_UPDATED, corrected_angle_deg,0,imuGeneration);
            break;
        case 5:
            // POV 光绘模式：发送剔除重力后的 X-Z 平面线性加速度 (单位 g)。
            EventBus::publish(EVENT_IMU_DATA_UPDATED, ax_raw - vx, az_raw - vz,imuGeneration);
            break;
        }
    }
}

void IRAM_ATTR imuDataReady(void)
{
    if (!imu_sem) // 确保信号量已初始化
        return;

    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    xSemaphoreGiveFromISR(imu_sem, &xHigherPriorityTaskWoken);
    if (xHigherPriorityTaskWoken == pdTRUE)
        portYIELD_FROM_ISR();
}

static int armMotionWake()
{
    if (IMU.model() == ICM42670::Model::Sensor42607P) {
        pinMode(PIN_IMU_INT, INPUT_PULLUP);
        // 32 register counts correspond to approximately 125 mg.
        return IMU.startWakeOnMotion(32);
    }
    return IMU.startWakeOnMotion(100);
}

static volatile bool wakeProbeEdge = false;

static void IRAM_ATTR recordWakeProbeEdge()
{
    wakeProbeEdge = true;
}

static void testMotionWake()
{
    if (IMU.model() != ICM42670::Model::Sensor42607P || !HAL::ICM42670P_ready()) {
        DualSerial.println("[WoM] Probe requires a sampling ICM-42607-P");
        return;
    }
    const int8_t previousMux = requestedMux;
    HAL::ICM42670P_stop();
    const int result = armMotionWake();
    if (result == 0) {
        wakeProbeEdge = false;
        attachInterrupt(PIN_IMU_INT, recordWakeProbeEdge, FALLING);
        DualSerial.println("[WoM] Armed; move the wand within 30 seconds");
        const uint32_t start = millis();
        while (!wakeProbeEdge && millis() - start < 30000) vTaskDelay(pdMS_TO_TICKS(10));
        const bool edge = wakeProbeEdge;
        // Keep reads outside the INT pulse if INT1 interferes with the bus.
        if (edge) vTaskDelay(pdMS_TO_TICKS(10));
        uint8_t axes = 0;
        const int status = IMU.motionWakeStatus(axes);
        DualSerial.printf("[WoM] IRQ=%d, SDA=%d, SCL=%d, axes=0x%02x, status=%d\n",
                          edge, digitalRead(PIN_IMU_SDA), digitalRead(PIN_IMU_SCL), axes, status);
        detachInterrupt(PIN_IMU_INT);
    } else {
        DualSerial.printf("[WoM] Arm failed at step %d\n", result);
    }
    HAL::ICM42670P_start(previousMux);
}

static void prepareMotionWake()
{
    if (sleepPreparation.load() != SleepPreparation::Pending) {
        sleepPreparation.store(SleepPreparation::Idle);
        return;
    }
    const int8_t previousMux = requestedMux;
    HAL::ICM42670P_stop();
    int result = armMotionWake();
    if (result == 0 && IMU.model() == ICM42670::Model::Sensor42607P &&
        digitalRead(PIN_IMU_INT) == LOW) result = -17;
    DualSerial.printf("[IMU] Wake-on-motion setup result=%d\n", result);
    auto expected = SleepPreparation::Pending;
    if (result == 0 && sleepPreparation.compare_exchange_strong(expected, SleepPreparation::Ready)) return;

    if (previousMux != -1) HAL::ICM42670P_start(previousMux);
    expected = SleepPreparation::Pending;
    if (!sleepPreparation.compare_exchange_strong(expected, SleepPreparation::Failed)) {
        sleepPreparation.store(SleepPreparation::Idle);
    }
}

static void icm42670p_task(void *pvParameters)
{
    SystemEvent event;
    QueueSetMemberHandle_t activated_member;
    while (1)
    {
        // 等待队列集中任一成员被激活（IMU数据就绪或事件队列有事件）
        activated_member = xQueueSelectFromSet(imu_queue_set,
            pdMS_TO_TICKS(IMU.model() == ICM42670::Model::Sensor42607P ? 10 : 50));
        if (activated_member == imu_sem)
        {
            if (xSemaphoreTake(imu_sem, 0) == pdTRUE)
            {
                if(imu_data_mux!=-1)IMU.getDataFromFifo(event_cb);
            }
        }
        else if(!activated_member && imu_data_mux!=-1){
            // Poll the 42607-P or recover a missed 42670-P FIFO interrupt.
            IMU.getDataFromFifo(event_cb);
        }
        else if (activated_member == icm42670p_queue)
        {
            if (xQueueReceive(icm42670p_queue, &event, 0) == pdTRUE)
            {
                if (sleepPreparation.load() == SleepPreparation::Ready) continue;
                switch (event.id)
                {
                case EVENT_IMU_SET_MUX:
                    HAL::ICM42670P_start(event.param1.i32);
                    break;
                case EVENT_IMU_RESET_MUX:
                    HAL::ICM42670P_stop();
                    break;
                case EVENT_IMU_PREPARE_SLEEP:
                    prepareMotionWake();
                    break;
                case EVENT_IMU_TEST_MOTION_WAKE:
                    testMotionWake();
                    break;
                }
            }
        }
        if(requestedMux!=-1&&!HAL::ICM42670P_ready()&&millis()-lastRestartMs>=1000){
            ++recoveries;HAL::ICM42670P_start(requestedMux);
        }
    }
}

void HAL::ICM42670P_stop()
{
    if (!icm42670p_task_handle)
        return;
    requestedMux = -1;
    imu_data_mux = -1; // 标记为未启动状态
    sampling.store(false);
    current_sta = -1;
    imuGeneration=resetGestureBuffer();detect_valid_gesture(0,0,true);
    IMU.enterSleepMode();
    DualSerial.println("[IMU] Stopped and entered sleep mode");
}

void HAL::ICM42670P_start(int8_t data_mux)
{
    if (data_mux != 1 && data_mux != 2 && data_mux != 3 && data_mux != 4 && data_mux != 5)
    {
        DualSerial.printf("[IMU] invalid parameter %d", data_mux);
        return; // 无效参数，拒绝启动
    }

    requestedMux = data_mux;
    imuGeneration=resetGestureBuffer();
    current_sta=detect_valid_gesture(0,0,true);
    if(imu_data_mux==-1||!ICM42670P_ready()){
        imu_data_mux=-1;lastRestartMs=millis();
        sampling.store(false);
        resetAttitude();
        IMU.enterSleepMode();
        if(IMU.enableDataFromFifoInterrupt(PIN_IMU_INT,imuDataReady)!=0){
            DualSerial.println("[IMU] Start failed; retry back to recover");return;
        }
    }
    imu_data_mux=data_mux;
    DualSerial.printf("[IMU] Mode %d\n",data_mux);
}

static char imuDiagBuf[256] = "not-initialized";

static void captureImuFailureDiag(int ret)
{
    Wire.end();
    pinMode(PIN_IMU_SDA, INPUT);
    pinMode(PIN_IMU_SCL, INPUT);
    pinMode(PIN_IMU_INT, INPUT);
    delay(2);
    const int sda = digitalRead(PIN_IMU_SDA);
    const int scl = digitalRead(PIN_IMU_SCL);
    const int irq = digitalRead(PIN_IMU_INT);

    Wire.begin(PIN_IMU_SDA, PIN_IMU_SCL);
    Wire.setTimeOut(50);
    Wire.setClock(100000);

    char found[64] = "";
    size_t fpos = 0;
    for (uint8_t addr = 0x08; addr <= 0x77; ++addr) {
        Wire.beginTransmission(addr);
        if (Wire.endTransmission() == 0 && fpos + 6 < sizeof(found)) {
            fpos += snprintf(found + fpos, sizeof(found) - fpos, "%s0x%02X", fpos ? "," : "", addr);
        }
    }
    if (!fpos) strcpy(found, "NONE");

    auto probe = [](uint8_t addr, int &err) -> uint8_t {
        Wire.beginTransmission(addr);
        Wire.write((uint8_t)0x75);
        err = Wire.endTransmission(false);
        if (err != 0) return 0xFF;
        if (Wire.requestFrom(addr, (uint8_t)1) != 1) { err = -9; return 0xFF; }
        return Wire.read();
    };
    int e68 = 0, e69 = 0;
    const uint8_t v68 = probe(0x68, e68);
    const uint8_t v69 = probe(0x69, e69);

    snprintf(imuDiagBuf, sizeof(imuDiagBuf),
             "FAILED(ret=%d) pins(SDA10=%d,SCL11=%d,INT12=%d) scan100k=[%s] 0x68(err=%d,id=0x%02X) 0x69(err=%d,id=0x%02X)",
             ret, sda, scl, irq, found, e68, v68, e69, v69);
}

bool HAL::ICM42670P_init()
{
    int ret;

    Wire.begin(PIN_IMU_SDA, PIN_IMU_SCL);

    // Initializing the ICM42670
    ret = IMU.begin();
    if (ret != 0)
    {
        captureImuFailureDiag(ret);
        DualSerial.print("[ERROR] ICM42670P initialization failed: ");
        DualSerial.println(imuDiagBuf);
        return false;
    }
    snprintf(imuDiagBuf, sizeof(imuDiagBuf), "OK(%s)", ICM42670P_modelName());
    // 此时传感器处于sleep模式

    // 创建事件队列并订阅事件总线
    icm42670p_queue = xQueueCreate(8, sizeof(SystemEvent));

    // 创建二值信号量
    imu_sem = xSemaphoreCreateBinary();

    // 创建队列集 (容量 = 队列长度 + 信号量长度)
    imu_queue_set = xQueueCreateSet(8 + 1);
    if (!icm42670p_queue || !imu_sem || !imu_queue_set) return false;

    // 将队列和信号量添加到队列集中
    xQueueAddToSet(icm42670p_queue, imu_queue_set);
    xQueueAddToSet(imu_sem, imu_queue_set);

    EventBus::subscribe(EVENT_IMU_SET_MUX, icm42670p_queue);
    EventBus::subscribe(EVENT_IMU_RESET_MUX, icm42670p_queue);
    EventBus::subscribe(EVENT_IMU_PREPARE_SLEEP, icm42670p_queue);
    EventBus::subscribe(EVENT_IMU_TEST_MOTION_WAKE, icm42670p_queue);

    xTaskCreatePinnedToCore(
        icm42670p_task,
        "ICM42670P_Task",
        4096,
        NULL,
        3,
        &icm42670p_task_handle,
        1);

    enable_AnimStatus();

    return true;
}

// 把 AnimStatus 动画的接口暴露给外部，某些需要夺舍overlay层的app在结束时通过调用这个函数来恢复AnimStatus动画
void HAL::enable_AnimStatus()
{
    HAL::ws2812_set_overlay(new AnimStatus(current_sta));
}

int8_t HAL::ICM42670P_getDataMux(void) { return imu_data_mux; }

bool HAL::ICM42670P_ready(){return imu_data_mux!=-1&&sampling.load()&&millis()-lastSampleMs<500;}
uint32_t HAL::ICM42670P_samples(){return sampleCount;}
uint32_t HAL::ICM42670P_sampleAge(){return sampleCount?millis()-lastSampleMs:UINT32_MAX;}
uint32_t HAL::ICM42670P_recoveries(){return recoveries;}

const char *HAL::ICM42670P_modelName()
{
    switch (IMU.model()) {
        case ICM42670::Model::Sensor42607P: return "ICM-42607-P";
        case ICM42670::Model::Sensor42670P: return "ICM-42670-P";
        default: return "";
    }
}

const char *HAL::ICM42670P_diagSummary()
{
    return imuDiagBuf;
}

bool HAL::ICM42670P_supportsMotionWake() { return IMU.model() != ICM42670::Model::Unknown; }

bool HAL::ICM42670P_idle(){
    if (WAND_42607_SLEEP_TRIAL && IMU.model() == ICM42670::Model::Sensor42607P) return false;
    return ICM42670P_supportsMotionWake()&&ICM42670P_ready()&&imu_data_mux==2&&current_sta==STATE_STILL_DETECTED;
}

bool HAL::ICM42670P_prepareSleep() {
    auto expected = SleepPreparation::Idle;
    if (!ICM42670P_supportsMotionWake() ||
        !sleepPreparation.compare_exchange_strong(expected, SleepPreparation::Pending)) return false;
    if (!EventBus::publish(EVENT_IMU_PREPARE_SLEEP)) {
        sleepPreparation.store(SleepPreparation::Idle);
        return false;
    }
    const uint32_t start = millis();
    while (sleepPreparation.load() == SleepPreparation::Pending && millis() - start < 2000) {
        vTaskDelay(pdMS_TO_TICKS(10));
    }
    expected = SleepPreparation::Pending;
    if (sleepPreparation.compare_exchange_strong(expected, SleepPreparation::Cancelled)) return false;
    if (expected == SleepPreparation::Ready) return true;
    sleepPreparation.store(SleepPreparation::Idle);
    return false;
}
