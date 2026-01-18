#ifndef SERIALPORTMANAGER_H
#define SERIALPORTMANAGER_H

#include <QObject>
#include <QSerialPort>
#include <QSerialPortInfo>
#include <QByteArray>

/**
 * @class SerialPortManager
 * @brief 串口管理类，封装底层串口操作
 *
 * 提供简洁的串口通信接口，支持串口的打开、关闭、配置和数据收发。
 * 通过信号槽机制与界面组件解耦，实现模块化设计。
 */
class SerialPortManager : public QObject
{
    Q_OBJECT

public:
    explicit SerialPortManager(QObject *parent = nullptr);
    ~SerialPortManager();

    // 串口基本操作接口
    bool openSerialPort(const QString &portName, qint32 baudRate);
    void closeSerialPort();
    bool isOpen() const;
    void writeData(const QByteArray &data);
    QList<QString> getAvailablePorts();
    QString getCurrentPortName() const;
    qint32 getCurrentBaudRate() const;

signals:
    void dataReceived(const QByteArray &data);       ///< 数据接收信号
    void portStatusChanged(bool isOpen);            ///< 串口状态变化信号
    void errorOccurred(const QString &errorMessage); ///< 错误发生信号

private slots:
    void handleReadyRead();                         ///< 处理数据接收
    void handleError(QSerialPort::SerialPortError error); ///< 处理错误

private:
    QSerialPort *m_serialPort;      ///< Qt串口对象
    QString m_currentPortName;       ///< 当前串口名称
    qint32 m_currentBaudRate;        ///< 当前波特率

    void setupSerialPort();          ///< 初始化串口配置
};

#endif // SERIALPORTMANAGER_H
