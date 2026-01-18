#ifndef CHARTWIDGET_H
#define CHARTWIDGET_H

#include <QWidget>
#include <QtCharts>

// 前向声明Qt Charts类
class QChart;
class QChartView;
class QLineSeries;
class QValueAxis;
class QTimer;

/**
 * @class ChartWidget
 * @brief 实时数据图表显示控件
 *
 * 使用Qt Charts实现实时数据曲线显示，支持动态更新、数据包解析和多种显示配置。
 * 提供滑动时间窗口显示，支持自定义Y轴范围和时间范围。
 */
class ChartWidget : public QWidget
{
    Q_OBJECT

public:
    explicit ChartWidget(QWidget *parent = nullptr);
    ~ChartWidget();

public slots:
    void addDataPoint(double value);                 ///< 添加单个数据点
    void processDataPacket(const QString &packet);   ///< 处理数据包
    void clearData();                                ///< 清除所有数据
    void setChartTitle(const QString &title);        ///< 设置图表标题
    void setYRange(double min, double max);          ///< 设置Y轴范围
    void setTimeRange(double seconds);               ///< 设置时间范围

private slots:
    void updateChart();                              ///< 更新图表显示

private:
    QChart *m_chart;                    ///< 图表对象
    QChartView *m_chartView;            ///< 图表视图
    QLineSeries *m_series;              ///< 数据序列
    QValueAxis *m_axisX;                ///< X轴（时间轴）
    QValueAxis *m_axisY;                ///< Y轴（数据轴）
    QTimer *m_updateTimer;              ///< 图表更新定时器

    QVector<QPointF> m_dataPoints;      ///< 数据点容器
    qint64 m_startTime;                ///< 开始时间戳（毫秒）
    double m_timeWindow;               ///< 显示时间窗口（秒）
    int m_maxPoints;                   ///< 最大数据点数
    double m_currentTimeOffset;        ///< 当前时间偏移（秒）

    void initializeChart();            ///< 初始化图表组件
    double parseNumericData(const QString &data); ///< 解析数值数据
};

#endif // CHARTWIDGET_H
