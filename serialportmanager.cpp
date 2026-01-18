#include "serialportmanager.h"
#include <QDebug>

/**
 * @brief 构造函数，初始化串口管理对象
 * @param parent 父对象指针，用于Qt对象树管理
 */
SerialPortManager::SerialPortManager(QObject *parent)
    : QObject(parent)
    , m_serialPort(new QSerialPort(this))
    , m_currentBaudRate(QSerialPort::Baud9600)
{
    setupSerialPort();
}

/**
 * @brief 析构函数，确保串口正确关闭
 */
SerialPortManager::~SerialPortManager()
{
    closeSerialPort();
}

/**
 * @brief 初始化串口配置和信号槽连接
 */
void SerialPortManager::setupSerialPort()
{
    // 连接数据可读信号
    connect(m_serialPort, &QSerialPort::readyRead,
            this, &SerialPortManager::handleReadyRead);

    // 连接错误信号
    connect(m_serialPort, &QSerialPort::errorOccurred,
            this, &SerialPortManager::handleError);
}

/**
 * @brief 打开指定串口
 * @param portName 串口名称(如"COM1", "/dev/ttyUSB0")
 * @param baudRate 波特率(如9600, 115200)
 * @return true-打开成功, false-打开失败
 */
bool SerialPortManager::openSerialPort(const QString &portName, qint32 baudRate)
{
    // 如果串口已打开，先关闭
    if (m_serialPort->isOpen()) {
        closeSerialPort();
    }

    // 配置串口参数
    m_serialPort->setPortName(portName);
    m_serialPort->setBaudRate(baudRate);
    m_serialPort->setDataBits(QSerialPort::Data8);
    m_serialPort->setStopBits(QSerialPort::OneStop);
    m_serialPort->setParity(QSerialPort::NoParity);

    // 尝试打开串口
    if (m_serialPort->open(QIODevice::ReadWrite)) {
        m_currentPortName = portName;
        m_currentBaudRate = baudRate;
        emit portStatusChanged(true);
        return true;
    }

    // 打开失败，发射错误信号
    emit errorOccurred(tr("无法打开串口: %1").arg(m_serialPort->errorString()));
    return false;
}

/**
 * @brief 关闭当前串口
 */
void SerialPortManager::closeSerialPort()
{
    if (m_serialPort->isOpen()) {
        m_serialPort->close();
        emit portStatusChanged(false);
    }
}

/**
 * @brief 检查串口是否打开
 * @return true-已打开, false-未打开
 */
bool SerialPortManager::isOpen() const
{
    return m_serialPort->isOpen();
}

/**
 * @brief 向串口发送数据
 * @param data 要发送的数据字节数组
 */
void SerialPortManager::writeData(const QByteArray &data)
{
    if (m_serialPort->isOpen()) {
        m_serialPort->write(data);
    } else {
        emit errorOccurred("串口未打开，无法发送数据");
    }
}

/**
 * @brief 获取系统可用串口列表
 * @return 可用串口名称列表
 */
QList<QString> SerialPortManager::getAvailablePorts()
{
    QList<QString> portList;
    foreach (const QSerialPortInfo &info, QSerialPortInfo::availablePorts()) {
        portList.append(info.portName());
    }
    return portList;
}

/**
 * @brief 获取当前使用的串口名称
 * @return 当前串口名称
 */
QString SerialPortManager::getCurrentPortName() const
{
    return m_currentPortName;
}

/**
 * @brief 获取当前设置的波特率
 * @return 当前波特率值
 */
qint32 SerialPortManager::getCurrentBaudRate() const
{
    return m_currentBaudRate;
}

/**
 * @brief 处理串口数据接收
 * 当有数据到达时自动调用，读取所有可用数据并转发
 */
void SerialPortManager::handleReadyRead()
{
    QByteArray data = m_serialPort->readAll();
    if (!data.isEmpty()) {
        emit dataReceived(data);
    }
}

/**
 * @brief 处理串口错误
 * @param error 错误类型代码
 */
void SerialPortManager::handleError(QSerialPort::SerialPortError error)
{
    if (error != QSerialPort::NoError) {
        emit errorOccurred(tr("串口错误: %1").arg(m_serialPort->errorString()));
    }
}
