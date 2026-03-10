#ifndef MESSAGESTRUCT_H
#define MESSAGESTRUCT_H

#include <QString>
#include <QList>

// bit 里的 Message
struct BitMessageItem
{
    QString code;
    QString min;
    QString max;
    QString unit;
    QString Offset;
    QString factor;
    int switch_result = 0;
    QString result;
};

// bit 项
struct BitItem
{
    QString name;
    int bit_start = 0;
    int bit_length = 0;
    QList<BitMessageItem> Message;
};

// byt 项
struct BytItem
{
    QString code;
    QString min;
    QString max;
    QString unit;
    QString Offset;
    QString factor;
    int switch_result = 0;
    QString result;
};

// data 项
struct DataItem
{
    QString code;
    QString name;
    QString dataType;
    int start = 0;
    int length = 0;
    int switch_bytbit = 0;
    QList<BytItem> byt;
    QList<BitItem> bit;
};

// 根结构体
struct MessageRoot
{
    QString id;
    QString name;
    QList<DataItem> data;
};

#endif // MESSAGESTRUCT_H
