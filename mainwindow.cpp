#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QMessageBox>
#include <QDebug>
#include <QVBoxLayout>

/**
 * @brief 构造函数，初始化主窗口组件
 * @param parent 父窗口指针
 */
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_serialManager(new SerialPortManager(this))
    , m_chartWidget(new ChartWidget(this))
    , m_isReceivingData(false)
{
    ui->setupUi(this);
    initializeUI();
    setupConnections();
}

/**
 * @brief 析构函数，清理界面资源
 */
MainWindow::~MainWindow()
{
    delete ui;
}

/**
 * @brief 初始化用户界面组件和默认状态
 */
void MainWindow::initializeUI()
{
    // 初始化波特率选项
    ui->comboBox_botelv->addItems({"9600", "115200"});
    ui->comboBox_botelv->setCurrentText("9600");

    // 初始化串口开关按钮
    ui->key_onoff_COM->setText("打开串口");

    // 初始化状态指示灯（红色表示关闭）
    ui->LED->setStyleSheet("background-color:red");

    // 设置图表控件布局
    QVBoxLayout *chartLayout = new QVBoxLayout(ui->chartContainer);
    chartLayout->addWidget(m_chartWidget);
    chartLayout->setContentsMargins(0, 0, 0, 0);
    ui->chartContainer->setLayout(chartLayout);

    // 初始刷新串口列表
    onRefreshPortsClicked();
}

/**
 * @brief 建立所有信号槽连接
 */
void MainWindow::setupConnections()
{
    // 连接串口管理器信号
    connect(m_serialManager, &SerialPortManager::dataReceived,
            this, &MainWindow::onDataReceived);
    connect(m_serialManager, &SerialPortManager::portStatusChanged,
            this, &MainWindow::onPortStatusChanged);
    connect(m_serialManager, &SerialPortManager::errorOccurred,
            this, &MainWindow::onErrorOccurred);

    // 连接界面按钮信号
    connect(ui->key_Refresh_COM, &QPushButton::clicked,
            this, &MainWindow::onRefreshPortsClicked);
    connect(ui->key_onoff_COM, &QPushButton::clicked,
            this, &MainWindow::onOpenClosePortClicked);
    connect(ui->key_COM_Tx, &QPushButton::clicked,
            this, &MainWindow::onSendDataClicked);
    connect(ui->key_COM_Tx_Clean, &QPushButton::clicked,
            this, &MainWindow::onClearTxClicked);
    connect(ui->key_COM_Rx_Clean, &QPushButton::clicked,
            this, &MainWindow::onClearRxClicked);
}

/**
 * @brief 刷新可用串口列表
 */
void MainWindow::onRefreshPortsClicked()
{
    ui->comboBox_available_COM->clear();
    QList<QString> ports = m_serialManager->getAvailablePorts();
    for (const QString &port : ports) {
        ui->comboBox_available_COM->addItem(port);
    }
}

/**
 * @brief 处理串口打开/关闭操作
 */
void MainWindow::onOpenClosePortClicked()
{
    if (!m_serialManager->isOpen()) {
        // 打开串口
        QString portName = ui->comboBox_available_COM->currentText();
        qint32 baudRate = getSelectedBaudRate();

        if (portName.isEmpty()) {
            QMessageBox::warning(this, "警告", "请选择有效的串口");
            return;
        }

        m_serialManager->openSerialPort(portName, baudRate);
    } else {
        // 关闭串口
        m_serialManager->closeSerialPort();
    }
}

/**
 * @brief 发送数据到串口
 */
void MainWindow::onSendDataClicked()
{
    QString text = ui->textEdit->toPlainText();
    if (!text.isEmpty()) {
        m_serialManager->writeData(text.toLatin1());
    }
}

/**
 * @brief 清除接收框内容
 */
void MainWindow::onClearRxClicked()
{
    ui->textBrowser->clear();
}

/**
 * @brief 清除发送框内容
 */
void MainWindow::onClearTxClicked()
{
    ui->textEdit->clear();
}

/**
 * @brief 处理接收到的串口数据
 * @param data 接收到的原始数据
 *
 * 支持数据包格式(@数据内容#)和普通文本格式的混合处理
 */
void MainWindow::onDataReceived(const QByteArray &data)
{
    QString receivedStr = QString::fromLatin1(data);

    for (int i = 0; i < receivedStr.length(); ++i) {
        QChar ch = receivedStr[i];

        if (ch == '@') {
            // 开始接收数据包
            m_isReceivingData = true;
            m_receiveBuffer.clear();
            m_receiveBuffer += ch;
        }
        else if (ch == '#' && m_isReceivingData) {
            // 结束数据包
            m_receiveBuffer += ch;
            m_isReceivingData = false;
            processDataPacket(m_receiveBuffer);
            ui->textBrowser->insertPlainText("[数据包] " + m_receiveBuffer + "\n");
            ui->textBrowser->moveCursor(QTextCursor::End);
        }
        else if (m_isReceivingData) {
            // 数据包内容
            m_receiveBuffer += ch;
        }
        else {
            // 普通文本内容
            ui->textBrowser->insertPlainText(QString(ch));
            ui->textBrowser->moveCursor(QTextCursor::End);
        }
    }
}

/**
 * @brief 处理完整的数据包
 * @param packet 数据包字符串
 */
void MainWindow::processDataPacket(const QString &packet)
{
    if (packet.length() >= 3) {
        QString dataContent = packet.mid(1, packet.length() - 2);
        statusBar()->showMessage("收到数据包: " + dataContent, 3000);
        m_chartWidget->processDataPacket(packet);
    }
}

/**
 * @brief 处理串口状态变化
 * @param isOpen 新的串口状态(true=打开, false=关闭)
 */
void MainWindow::onPortStatusChanged(bool isOpen)
{
    updatePortStatusIndicator(isOpen);
    ui->key_onoff_COM->setText(isOpen ? "关闭串口" : "打开串口");
}

/**
 * @brief 处理串口错误信息
 * @param errorMessage 错误描述信息
 */
void MainWindow::onErrorOccurred(const QString &errorMessage)
{
    QMessageBox::critical(this, "错误", errorMessage);
}

/**
 * @brief 更新串口状态指示灯
 * @param isOpen 串口状态
 */
void MainWindow::updatePortStatusIndicator(bool isOpen)
{
    QString styleSheet = isOpen ? "background-color:green" : "background-color:red";
    ui->LED->setStyleSheet(styleSheet);
}

/**
 * @brief 获取选择的波特率值
 * @return 对应的波特率数值
 */
qint32 MainWindow::getSelectedBaudRate() const
{
    QString baudText = ui->comboBox_botelv->currentText();
    return baudText == "115200" ? QSerialPort::Baud115200 : QSerialPort::Baud9600;
}
