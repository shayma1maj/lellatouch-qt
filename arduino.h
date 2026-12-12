#ifndef ARDUINO_H
#define ARDUINO_H

#include <QObject>
#include <QSerialPort>
#include <QSerialPortInfo>

class Arduino : public QObject {
    Q_OBJECT
    Q_PROPERTY(QSerialPort* serialPort READ getSerialPort CONSTANT)

public:
    explicit Arduino(QObject *parent = nullptr);
    ~Arduino();

    bool openPort(const QString &portName);
    void closePort();
    void writeCommand(const QByteArray &command);
    QSerialPort* getSerialPort() const { return serialPort; }
    bool isOpen(); // Nouvelle méthode pour vérifier si le port est ouvert

signals:
    void dataReceived(const QByteArray &data);
    void errorOccurred(const QString &error);

private slots:
    void readData();

private:
    QSerialPort *serialPort;
};

#endif // ARDUINO_H
