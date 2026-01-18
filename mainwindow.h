#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "serialportmanager.h"
#include "chartwidget.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

/**
 * @class MainWindow
 * @brief 主窗口类，负责管理整个应用程序的界面和功能协调
 *
 * 该类集成了串口通信和图表显示功能，提供完整的串口数据监控解决方案。
 * 支持串口的打开/关闭、数据收发、实时曲线显示等功能。
 */
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    // 串口操作相关槽函数
    void onRefreshPortsClicked();           ///< 刷新可用串口列表
    void onOpenClosePortClicked();          ///< 打开/关闭串口
    void onSendDataClicked();               ///< 发送数据
    void onClearRxClicked();                ///< 清除接收框
    void onClearTxClicked();                ///< 清除发送框

    // 串口数据接收和处理槽函数
    void onDataReceived(const QByteArray &data);        ///< 处理接收到的数据
    void onPortStatusChanged(bool isOpen);              ///< 处理串口状态变化
    void onErrorOccurred(const QString &errorMessage); ///< 处理错误信息

private:
    Ui::MainWindow *ui;                     ///< 界面对象指针
    SerialPortManager *m_serialManager;     ///< 串口管理对象
    ChartWidget *m_chartWidget;             ///< 图表显示控件
    QString m_receiveBuffer;                ///< 数据接收缓冲区
    bool m_isReceivingData;                 ///< 数据包接收状态标志

    /**
     * @brief 初始化用户界面
     * 设置控件默认值、初始状态和布局
     */
    void initializeUI();

    /**
     * @brief 建立信号槽连接
     * 连接界面控件信号到对应的槽函数
     */
    void setupConnections();

    /**
     * @brief 更新串口状态指示灯
     * @param isOpen 串口状态(true=打开, false=关闭)
     */
    void updatePortStatusIndicator(bool isOpen);

    /**
     * @brief 获取选择的波特率值
     * @return 对应的波特率数值
     */
    qint32 getSelectedBaudRate() const;

    /**
     * @brief 处理数据包
     * @param packet 完整的数据包字符串(包含@和#标记)
     */
    void processDataPacket(const QString &packet);
};

#endif // MAINWINDOW_H
