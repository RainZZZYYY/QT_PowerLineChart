#include "chartwidget.h"
#include <QChart>
#include <QChartView>
#include <QLineSeries>
#include <QValueAxis>
#include <QDateTime>
#include <QDebug>
#include <QVBoxLayout>
#include <QPainter>
#include <QTimer>

/**
 * @brief 构造函数，初始化图表控件
 * @param parent 父窗口指针
 */
ChartWidget::ChartWidget(QWidget *parent)
    : QWidget(parent)
    , m_timeWindow(10.0)  // 默认显示10秒数据
    , m_startTime(QDateTime::currentMSecsSinceEpoch())
    , m_currentTimeOffset(0.0)
{
    // 计算最大数据点数（每秒10个点 * 时间窗口）
    m_maxPoints = static_cast<int>(m_timeWindow * 10);

    initializeChart();

    // 创建垂直布局
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->addWidget(m_chartView);
    layout->setContentsMargins(0, 0, 0, 0);

    // 创建定时器用于定期更新图表显示
    m_updateTimer = new QTimer(this);
    connect(m_updateTimer, &QTimer::timeout, this, &ChartWidget::updateChart);
    m_updateTimer->start(100);  // 每100毫秒更新一次
}

/**
 * @brief 析构函数，停止定时器
 */
ChartWidget::~ChartWidget()
{
    m_updateTimer->stop();
}

/**
 * @brief 初始化图表组件和样式
 */
void ChartWidget::initializeChart()
{
    // 创建图表对象
    m_chart = new QChart();
    m_chart->setTitle("实时数据曲线");
    m_chart->setTheme(QChart::ChartThemeDark);

    // 创建数据序列
    m_series = new QLineSeries();
    m_series->setName("实时数据");
    m_series->setColor(Qt::yellow);
    m_series->setPen(QPen(Qt::yellow, 2));
    m_chart->addSeries(m_series);

    // 创建坐标轴
    m_axisX = new QValueAxis();
    m_axisY = new QValueAxis();

    // 配置X轴（时间轴）
    m_axisX->setTitleText("时间 (秒)");
    m_axisX->setLabelFormat("%.1f");
    m_axisX->setRange(0, m_timeWindow);
    m_axisX->setTickCount(6);

    // 配置Y轴（数据轴）
    m_axisY->setTitleText("数值");
    m_axisY->setLabelFormat("%.0f");
    m_axisY->setRange(0, 4096);
    m_axisY->setTickCount(9);

    // 添加坐标轴到图表
    m_chart->addAxis(m_axisX, Qt::AlignBottom);
    m_chart->addAxis(m_axisY, Qt::AlignLeft);
    m_series->attachAxis(m_axisX);
    m_series->attachAxis(m_axisY);

    // 创建图表视图
    m_chartView = new QChartView(m_chart);
    m_chartView->setRenderHint(QPainter::Antialiasing);

    // 配置黑色主题
    m_chartView->setBackgroundBrush(QBrush(Qt::black));
    m_chart->setBackgroundBrush(QBrush(Qt::black));
    m_chart->setTitleBrush(QBrush(Qt::white));
    m_axisX->setLabelsColor(Qt::white);
    m_axisY->setLabelsColor(Qt::white);
    m_axisX->setTitleBrush(QBrush(Qt::white));
    m_axisY->setTitleBrush(QBrush(Qt::white));

    // 配置网格线
    m_axisX->setGridLineVisible(true);
    m_axisY->setGridLineVisible(true);
    m_axisX->setGridLineColor(QColor(100, 100, 100));
    m_axisY->setGridLineColor(QColor(100, 100, 100));
}

/**
 * @brief 添加数据点到图表
 * @param value 数据值
 */
void ChartWidget::addDataPoint(double value)
{
    // 计算相对于开始时间的时间偏移（秒）
    qint64 currentTime = QDateTime::currentMSecsSinceEpoch();
    double timeOffset = (currentTime - m_startTime) / 1000.0;

    // 添加数据点
    m_dataPoints.append(QPointF(timeOffset, value));
    m_currentTimeOffset = timeOffset;

    // 保持数据点数量不超过最大值
    while (m_dataPoints.size() > m_maxPoints) {
        m_dataPoints.removeFirst();
    }
}

/**
 * @brief 定时更新图表显示
 */
void ChartWidget::updateChart()
{
    if (m_dataPoints.isEmpty()) {
        return;
    }

    // 清空序列重新绘制
    m_series->clear();

    // 计算显示的起始时间（滑动窗口）
    double displayStartTime = 0;
    if (m_currentTimeOffset > m_timeWindow) {
        displayStartTime = m_currentTimeOffset - m_timeWindow;
    }

    // 添加有效数据点到序列
    for (const QPointF &point : m_dataPoints) {
        if (point.x() >= displayStartTime) {
            double adjustedX = point.x() - displayStartTime;
            m_series->append(adjustedX, point.y());
        }
    }

    // 更新X轴显示范围
    double maxDisplayTime = m_currentTimeOffset;
    if (maxDisplayTime > m_timeWindow) {
        maxDisplayTime = m_timeWindow;
    }
    m_axisX->setRange(0, maxDisplayTime);

    // 强制刷新图表
    m_chartView->update();
}

/**
 * @brief 处理数据包，解析并更新图表
 * @param packet 数据包字符串，格式为@数据内容#
 */
void ChartWidget::processDataPacket(const QString &packet)
{
    if (packet.length() < 3) return;

    // 提取数据内容（去除@和#）
    QString dataContent = packet.mid(1, packet.length() - 2);

    // 尝试解析为数值
    bool ok;
    double value = dataContent.toDouble(&ok);

    if (ok) {
        // 纯数值数据
        addDataPoint(value);
    } else {
        // 尝试解析键值对格式（如"温度:25.5"）
        if (dataContent.contains(":")) {
            QStringList parts = dataContent.split(":");
            if (parts.size() == 2) {
                value = parts[1].toDouble(&ok);
                if (ok) {
                    addDataPoint(value);
                    setChartTitle(parts[0] + " 实时曲线");
                }
            }
        }
    }
}

/**
 * @brief 清除所有图表数据
 */
void ChartWidget::clearData()
{
    m_series->clear();
    m_dataPoints.clear();
    m_startTime = QDateTime::currentMSecsSinceEpoch();
    m_currentTimeOffset = 0.0;

    // 重置X轴范围
    m_axisX->setRange(0, m_timeWindow);
    updateChart();
}

/**
 * @brief 设置图表标题
 * @param title 标题文本
 */
void ChartWidget::setChartTitle(const QString &title)
{
    m_chart->setTitle(title);
}

/**
 * @brief 设置Y轴显示范围
 * @param min 最小值
 * @param max 最大值
 */
void ChartWidget::setYRange(double min, double max)
{
    m_axisY->setRange(min, max);
}

/**
 * @brief 设置显示时间范围
 * @param seconds 时间窗口大小（秒）
 */
void ChartWidget::setTimeRange(double seconds)
{
    m_timeWindow = seconds;
    m_maxPoints = static_cast<int>(m_timeWindow * 10);

    // 更新X轴范围
    double maxDisplayTime = m_currentTimeOffset;
    if (maxDisplayTime > m_timeWindow) {
        maxDisplayTime = m_timeWindow;
    }
    m_axisX->setRange(0, maxDisplayTime);

    // 根据时间窗口调整刻度数量
    int tickCount = qMax(2, qMin(static_cast<int>(m_timeWindow) + 1, 11));
    m_axisX->setTickCount(tickCount);
}

/**
 * @brief 解析数值数据
 * @param data 数据字符串
 * @return 解析出的数值，解析失败返回0.0
 */
double ChartWidget::parseNumericData(const QString &data)
{
    bool ok;
    double value = data.toDouble(&ok);
    return ok ? value : 0.0;
}
