#include "DataManager.h"
#include <QFile>
#include <QJsonDocument>
#include <QFileDialog>

// 单例实例指针（全局唯一）
DataManager* DataManager::inst = nullptr;

// 构造函数
DataManager::DataManager(QObject *parent) : QObject(parent) {}

/**
 * @brief 单例获取接口（全局唯一实例）
 * @return DataManager* 数据管理器实例
 */
DataManager* DataManager::instance()
{
    if (!inst)
        inst = new DataManager;
    return inst;
}

/**
 * @brief 清空所有数据（重置根节点结构体）
 */
void DataManager::clearAll()
{
    m_root = MessageRoot();
}

/**
 * @brief 获取根数据结构体（引用，可直接修改）
 * @return MessageRoot& 根数据
 */
MessageRoot& DataManager::getRoot()
{
    return m_root;
}

QJsonObject DataManager::toJson() const
{
    QJsonObject obj;

    // 顶层顺序：id → name → data
    obj["id"] = m_root.id;
    obj["name"] = m_root.name;

    QJsonArray dataArr;
    for (const auto& dataItem : m_root.data) {
        QJsonObject d;

        d["code"] = dataItem.code;
        d["name"] = dataItem.name;
        d["dataType"] = dataItem.dataType;
        d["start"] = dataItem.start;
        d["length"] = dataItem.length;
        d["switch_bytbit"] = dataItem.switch_bytbit;

        // byt 数组（顺序也完全按你要求）
        QJsonArray bytArr;
        for (const auto& b : dataItem.byt) {
            QJsonObject byto;
            byto["code"] = b.code;
            byto["min"] = b.min;
            byto["max"] = b.max;
            byto["unit"] = b.unit;
            byto["Offset"] = b.Offset;
            byto["factor"] = b.factor;
            byto["switch_result"] = b.switch_result;
            byto["result"] = b.result;
            bytArr.append(byto);
        }
        d["byt"] = bytArr;

        // bit 数组
        QJsonArray bitArr;
        for (const auto& bit : dataItem.bit) {
            QJsonObject bobj;
            bobj["name"] = bit.name;
            bobj["bit_start"] = bit.bit_start;
            bobj["bit_length"] = bit.bit_length;

            QJsonArray msgArr;
            for (const auto& msg : bit.Message) {
                QJsonObject mobj;
                mobj["code"] = msg.code;
                mobj["min"] = msg.min;
                mobj["max"] = msg.max;
                mobj["unit"] = msg.unit;
                mobj["Offset"] = msg.Offset;
                mobj["factor"] = msg.factor;
                mobj["switch_result"] = msg.switch_result;
                mobj["result"] = msg.result;
                msgArr.append(mobj);
            }
            bobj["Message"] = msgArr;
            bitArr.append(bobj);
        }
        d["bit"] = bitArr;

        dataArr.append(d);
    }

    obj["data"] = dataArr;
    return obj;
}

/**
 * @brief 保存 JSON 到文件
 * @param filePath 可选路径，为空则弹出文件保存框
 */
void DataManager::saveJsonFile(const QString& filePath)
{
    QString path = filePath;
    if (path.isEmpty()) {
        path = QFileDialog::getSaveFileName(nullptr, "保存", "out.json", "JSON (*.json)");
        if (path.isEmpty()) return;
    }

    QFile f(path);
    if (!f.open(QFile::WriteOnly | QFile::Text)) return;

    // =====================
    // 手动输出 JSON
    // =====================
    QString json;

    // 顶层
    json += "{\n";
    json += "    \"id\": \"" + m_root.id + "\",\n";
    json += "    \"name\": \"" + m_root.name + "\",\n";
    json += "    \"data\": [\n";

    int dataCount = m_root.data.size();
    for (int i=0; i<dataCount; i++) {
        const auto& item = m_root.data[i];
        json += "        {\n";

        // ======================
        // 固定顺序
        // code → name → dataType → start → length → switch_bytbit → byt → bit
        // ======================
        json += "            \"code\": \"" + item.code + "\",\n";
        json += "            \"name\": \"" + item.name + "\",\n";
        json += "            \"dataType\": \"" + item.dataType + "\",\n";
        json += "            \"start\": " + QString::number(item.start) + ",\n";
        json += "            \"length\": " + QString::number(item.length) + ",\n";
        json += "            \"switch_bytbit\": " + QString::number(item.switch_bytbit) + ",\n";

        // byt 数组
        json += "            \"byt\": [\n";
        int bytCount = item.byt.size();
        for (int j=0; j<bytCount; j++) {
            const auto& b = item.byt[j];
            json += "                {\n";
            json += "                    \"code\": \"" + b.code + "\",\n";
            json += "                    \"min\": \"" + b.min + "\",\n";
            json += "                    \"max\": \"" + b.max + "\",\n";
            json += "                    \"unit\": \"" + b.unit + "\",\n";
            json += "                    \"Offset\": \"" + b.Offset + "\",\n";
            json += "                    \"factor\": \"" + b.factor + "\",\n";
            json += "                    \"switch_result\": " + QString::number(b.switch_result) + ",\n";
            json += "                    \"result\": \"\"\n";
            json += "                }";
            if (j != bytCount-1) json += ",";
            json += "\n";
        }
        json += "            ],\n";

        // bit 数组
        json += "            \"bit\": [\n";
        int bitCount = item.bit.size();
        for (int k=0; k<bitCount; k++) {
            const auto& b = item.bit[k];
            json += "                {\n";
            json += "                    \"name\": \"" + b.name + "\",\n";
            json += "                    \"bit_start\": " + QString::number(b.bit_start) + ",\n";
            json += "                    \"bit_length\": " + QString::number(b.bit_length) + ",\n";
            json += "                    \"Message\": [\n";

            int msgCount = b.Message.size();
            for (int m=0; m<msgCount; m++) {
                const auto& msg = b.Message[m];
                json += "                        {\n";
                json += "                            \"code\": \"" + msg.code + "\",\n";
                json += "                            \"min\": \"" + msg.min + "\",\n";
                json += "                            \"max\": \"" + msg.max + "\",\n";
                json += "                            \"unit\": \"" + msg.unit + "\",\n";
                json += "                            \"Offset\": \"" + msg.Offset + "\",\n";
                json += "                            \"factor\": \"" + msg.factor + "\",\n";
                json += "                            \"switch_result\": " + QString::number(msg.switch_result) + ",\n";
                json += "                            \"result\": \"\"\n";
                json += "                        }";
                if (m != msgCount-1) json += ",";
                json += "\n";
            }

            json += "                    ]\n";
            json += "                }";
            if (k != bitCount-1) json += ",";
            json += "\n";
        }
        json += "            ]\n";

        json += "        }";
        if (i != dataCount-1) json += ",";
        json += "\n";
    }

    json += "    ]\n";
    json += "}";

    f.write(json.toUtf8());
    f.close();
}
