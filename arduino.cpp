#include "arduino.h"
#include <QDebug>

Arduino::Arduino(QObject *parent) : QObject(parent), serialPort(new QSerialPort(this)) {
    connect(serialPort, &QSerialPort::readyRead, this, &Arduino::readData);
    connect(serialPort, &QSerialPort::errorOccurred, this, [this](QSerialPort::SerialPortError error) {
        if (error != QSerialPort::NoError) {
            emit errorOccurred(serialPort->errorString());
        }
    });
}

Arduino::~Arduino() {
    closePort();
    delete serialPort;
}

bool Arduino::openPort(const QString &portName) {
    serialPort->setPortName(portName);
    serialPort->setBaudRate(QSerialPort::Baud57600);
    serialPort->setDataBits(QSerialPort::Data8);
    serialPort->setParity(QSerialPort::NoParity);
    serialPort->setStopBits(QSerialPort::OneStop);
    serialPort->setFlowControl(QSerialPort::NoFlowControl);

    if (serialPort->open(QIODevice::ReadWrite)) {
        qDebug() << "Port série ouvert :" << portName;
        return true;
    } else {
        qDebug() << "Échec de l'ouverture du port série :" << serialPort->errorString();
        return false;
    }
}

void Arduino::closePort() {
    if (serialPort->isOpen()) {
        serialPort->close();
        qDebug() << "Port série fermé.";
    }
}

void Arduino::writeCommand(const QByteArray &command) {
    if (serialPort->isOpen()) {
        serialPort->write(command);
        serialPort->flush();
        qDebug() << "Commande envoyée :" << command;
    } else {
        emit errorOccurred("Port série non ouvert !");
    }
}

void Arduino::readData() {
    QByteArray data = serialPort->readAll();
    emit dataReceived(data);
    qDebug() << "Données reçues :" << data;
}

bool Arduino::isOpen() {
    return serialPort->isOpen();
}
