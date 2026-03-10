#include "dropareawidget.h"
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QLabel>
#include <QMimeData>
#include <QDataStream>
#include <QMessageBox>
#include <QKeyEvent>
#include <QFrame>
#include <QApplication>
#include <QFileDialog>
#include <QMenu>
#include <QAction>
#include <QDebug>
#include <QStyledItemDelegate>
#include <QPainter>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>

namespace
{
    static QTreeWidgetItem* readPathItem(QDataStream& ds)
    {
        QString path;
        int cnt;
        ds >> path >> cnt;

        auto item = new QTreeWidgetItem;
        QString name = path.split('/').last();
        item->setText(1, name);
        item->setText(2, "");
        for (int i = 0; i < cnt; ++i)
            item->addChild(readPathItem(ds));
        return item;
    }

    class DropTree : public QTreeWidget
    {
    public:
        explicit DropTree(QWidget* p = nullptr) : QTreeWidget(p)
        {
            setAcceptDrops(true);
            setDropIndicatorShown(true);
            setDragDropMode(QAbstractItemView::DropOnly);
            setIndentation(18);

            setColumnCount(3);
            setHeaderLabels({"序号", "节点", "值"});
            setColumnWidth(0, 50);
            setColumnWidth(1, 220);
            setAlternatingRowColors(true);
        }

        // 正确：全树递归编号，所有层级（根/子/孙/曾孙）都显示序号
        void refreshTreeNumbers() {
            int num = 1;
            for (int i = 0; i < topLevelItemCount(); ++i) {
                refreshItemRecursive(topLevelItem(i), num);
            }
        }

    private:
        void refreshItemRecursive(QTreeWidgetItem* item, int& num) {
            if (!item) return;

            // 正确写法：QString::number()
            item->setText(0, QString::number(num++));

            // 递归遍历所有子节点、孙子节点
            for (int i = 0; i < item->childCount(); ++i) {
                refreshItemRecursive(item->child(i), num);
            }
        }

    protected:
        bool dropMimeData(QTreeWidgetItem* parent, int idx, const QMimeData* data, Qt::DropAction action) override
        {
            if (!data->hasFormat("application/x-treewidget-items"))
                return false;

            QByteArray ba = data->data("application/x-treewidget-items");
            QDataStream ds(ba);
            quint8 ver;
            ds >> ver;
            int count;
            ds >> count;

            QStringList texts;
            int pos = idx;

            for (int i = 0; i < count; ++i)
            {
                auto item = readPathItem(ds);
                texts << item->text(1);
                if (parent)
                    parent->insertChild(pos++, item);
                else
                    insertTopLevelItem(pos++, item);
            }

            refreshTreeNumbers();

            auto owner = qobject_cast<DropAreaWidget*>(parentWidget());
            if (owner)
                owner->saveDropState(texts, parent, idx);

            // ====================== 新增：拖放后刷新JSON预览 ======================
            owner->refreshJsonPreview();

            return true;
        }

        QStringList mimeTypes() const override
        {
            return {"application/x-treewidget-items"};
        }
    };
}

DropAreaWidget::DropAreaWidget(QWidget *parent) : QWidget(parent)
{
    QHBoxLayout* mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(0,0,0,0);
    mainLayout->setSpacing(15);

    m_tree = new DropTree(this);
    m_tree->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_tree->setStyleSheet(R"(
        QTreeWidget::item:alternate {
            background-color: #ffeeee;
        }
        QTreeWidget::item:!alternate {
            background-color: #eeeeff;
        }
    )");

    QVBoxLayout* dropLayout = new QVBoxLayout;
    dropLayout->addWidget(new QLabel("拖放区域"));
    dropLayout->addWidget(m_tree);
    mainLayout->addLayout(dropLayout,6);

    // ====================== 右侧布局：节点值设置 + JSON实时预览 ======================
    QVBoxLayout* valueLayout = new QVBoxLayout;
    valueLayout->addWidget(new QLabel("<b>节点值设置</b>"));
    QFrame* line = new QFrame;
    line->setFrameShape(QFrame::HLine);
    valueLayout->addWidget(line);

    valueLayout->addWidget(new QLabel("当前节点："));
    m_nodeNameLabel = new QLabel("未选中节点", this);
    valueLayout->addWidget(m_nodeNameLabel);

    valueLayout->addWidget(new QLabel("设置值："));
    m_valueEdit = new QLineEdit(this);
    valueLayout->addWidget(m_valueEdit);

    m_saveBtn = new QPushButton("保存值", this);
    m_exportBtn = new QPushButton("导出 JSON", this);
    valueLayout->addWidget(m_saveBtn);
    valueLayout->addWidget(m_exportBtn);

    // ====================== 新增：JSON实时预览区域 ======================
    QFrame* line2 = new QFrame;
    line2->setFrameShape(QFrame::HLine);
    valueLayout->addWidget(line2);
    valueLayout->addWidget(new QLabel("<b>JSON 实时预览</b>"));

    m_jsonPreviewEdit = new QTextEdit(this);
    m_jsonPreviewEdit->setReadOnly(true);
    m_jsonPreviewEdit->setStyleSheet("font-family: Consolas; font-size: 20px;");
    valueLayout->addWidget(m_jsonPreviewEdit);

//    valueLayout->addStretch();
    mainLayout->addLayout(valueLayout,4);

    // 右键菜单
    m_menu = new QMenu(this);
    QAction* del = new QAction("删除节点", this);
    connect(del, &QAction::triggered, this, &DropAreaWidget::deleteSelectedNode);
    m_menu->addAction(del);

    m_tree->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(m_tree, &QTreeWidget::customContextMenuRequested, [this](QPoint p) {
        auto item = m_tree->itemAt(p);
        if (!item) return;
        m_tree->setCurrentItem(item);
        m_nodeNameLabel->setText(item->text(1));
        m_valueEdit->setText(item->text(2));
        m_menu->exec(m_tree->mapToGlobal(p));
    });

    connect(m_tree, &QTreeWidget::itemClicked, [this](QTreeWidgetItem* item) {
        if (!item) return;
        m_nodeNameLabel->setText(item->text(1));
        m_valueEdit->setText(item->text(2));
    });

    connect(m_saveBtn, &QPushButton::clicked, this, &DropAreaWidget::saveNodeValue);
    connect(m_exportBtn, &QPushButton::clicked, this, &DropAreaWidget::exportJson);

    qApp->installEventFilter(this);

    // 初始化预览
    refreshJsonPreview();
}

// ====================== 核心：实时刷新JSON预览 ======================
void DropAreaWidget::refreshJsonPreview()
{
    if (!m_jsonPreviewEdit) return;

    auto& root = DataManager::instance()->getRoot();

    // ======================
    // 真正判断：有没有数据（tree 里有节点 = 有数据）
    // ======================
    bool hasDataInTree = (m_tree->topLevelItemCount() > 0);

    // 没有任何节点 → 预览清空为空白
    if (!hasDataInTree && root.data.isEmpty()) {
        m_jsonPreviewEdit->clear();
        return;
    }

    // ======================
    // 有数据 → 输出严格格式 JSON
    // ======================
    QString json;

    json += "{\n";
    json += "    \"id\": \"" + root.id + "\",\n";
    json += "    \"name\": \"" + root.name + "\",\n";
    json += "    \"data\": [\n";

    int dataCount = root.data.size();
    int realOutputCount = 0;

    for (int i = 0; i < dataCount; i++) {
        const auto& item = root.data[i];

        // 只过滤完全空白的无效项
        if (item.code.isEmpty() && item.name.isEmpty() && item.byt.isEmpty() && item.bit.isEmpty())
            continue;

        if (realOutputCount > 0)
            json += ",\n";

        json += "        {\n";
        json += "            \"code\": \"" + item.code + "\",\n";
        json += "            \"name\": \"" + item.name + "\",\n";
        json += "            \"dataType\": \"" + item.dataType + "\",\n";
        json += "            \"start\": " + QString::number(item.start) + ",\n";
        json += "            \"length\": " + QString::number(item.length) + ",\n";
        json += "            \"switch_bytbit\": " + QString::number(item.switch_bytbit) + ",\n";

        // byt
        json += "            \"byt\": [\n";
        int bytCount = item.byt.size();
        for (int j = 0; j < bytCount; j++) {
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

        // bit
        json += "            \"bit\": [\n";
        int bitCount = item.bit.size();
        for (int k = 0; k < bitCount; k++) {
            const auto& b = item.bit[k];
            json += "                {\n";
            json += "                    \"name\": \"" + b.name + "\",\n";
            json += "                    \"bit_start\": " + QString::number(b.bit_start) + ",\n";
            json += "                    \"bit_length\": " + QString::number(b.bit_length) + ",\n";
            json += "                    \"Message\": [\n";

            int msgCount = b.Message.size();
            for (int m = 0; m < msgCount; m++) {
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

        realOutputCount++;
    }

    json += "\n    ]\n";
    json += "}";

    m_jsonPreviewEdit->setPlainText(json);
}
bool DropAreaWidget::eventFilter(QObject* w, QEvent* e)
{
    if (e->type() == QKeyEvent::KeyPress)
    {
        QKeyEvent* ke = static_cast<QKeyEvent*>(e);
        if (ke->matches(QKeySequence::Undo))
        {
            undoLastAction();
            return true;
        }
    }
    return QWidget::eventFilter(w,e);
}

void DropAreaWidget::saveNodeValue()
{
    auto item = m_tree->currentItem();
    if (!item)
    {
        QMessageBox::warning(this,"提示","请先选中节点！");
        return;
    }

    QString oldVal = item->text(2);
    QString newVal = m_valueEdit->text().trimmed();
    if (oldVal == newVal) return;

    QString path = getItemPath(item);
    updateDataManagerByPath(path, newVal);
    saveEditState(item, oldVal, newVal);
    item->setText(2, newVal);

    // ====================== 新增：修改值后刷新JSON预览 ======================
    refreshJsonPreview();
}

void DropAreaWidget::updateDataManagerByPath(const QString& path, const QString& value)
{
    auto& root = DataManager::instance()->getRoot();
    QString fullPath = path;
    if (!path.startsWith("data/") && path != "id" && path != "name") {
        fullPath = "data/" + path;
    }

    QStringList parts = fullPath.split('/');
    if (path == "id") { root.id = value; return; }
    if (path == "name") {
        if (root.data.isEmpty()) { root.name = value; return; }
        else { fullPath = "data/name"; parts = fullPath.split('/'); }
    }

    if (parts.size() < 2 || parts[0] != "data") return;

    DataItem* targetData = nullptr;
    if (parts[1] == "code") {
        for (auto& d : root.data) {
            if (d.code == value) { targetData = &d; break; }
        }
        if (!targetData) {
            root.data.append(DataItem());
            targetData = &root.data.last();
        }
    }
    if (!targetData) {
        if (root.data.isEmpty()) root.data.append(DataItem());
        targetData = &root.data.last();
    }

    if (parts.size() == 2) {
        QString f = parts[1];
        if (f == "code") targetData->code = value;
        else if (f == "name") targetData->name = value;
        else if (f == "dataType") targetData->dataType = value;
        else if (f == "start") targetData->start = value.toInt();
        else if (f == "length") targetData->length = value.toInt();
        else if (f == "switch_bytbit") targetData->switch_bytbit = value.toInt();
        return;
    }

    if (parts[1] == "byt") {
        if (targetData->byt.isEmpty()) targetData->byt.append(BytItem());
        BytItem& byt = targetData->byt.last();
        QString f = parts[2];
        if (f == "code")   byt.code = value;
        else if (f == "min")    byt.min = value;
        else if (f == "max")    byt.max = value;
        else if (f == "unit")   byt.unit = value;
        else if (f == "Offset") byt.Offset = value;
        else if (f == "factor") byt.factor = value;
        else if (f == "switch_result") byt.switch_result = value.toInt();
        else if (f == "result") byt.result = value;
        return;
    }

    if (parts[1] == "bit") {
        if (parts.size() == 3 && parts[2] == "name") {
            targetData->bit.append(BitItem());
        }
        if (targetData->bit.isEmpty()) targetData->bit.append(BitItem());
        BitItem& bit = targetData->bit.last();
        if (parts.size() == 3) {
            QString f = parts[2];
            if (f == "name") bit.name = value;
            else if (f == "bit_start") bit.bit_start = value.toInt();
            else if (f == "bit_length") bit.bit_length = value.toInt();
            return;
        }
        if (parts.size() >= 4 && parts[2] == "Message") {
            if (bit.Message.isEmpty()) bit.Message.append(BitMessageItem());
            BitMessageItem& msg = bit.Message.last();
            QString f = parts[3];
            if (f == "code")   msg.code = value;
            else if (f == "min")    msg.min = value;
            else if (f == "max")    msg.max = value;
            else if (f == "unit")   msg.unit = value;
            else if (f == "Offset") msg.Offset = value;
            else if (f == "factor") msg.factor = value;
            else if (f == "switch_result") msg.switch_result = value.toInt();
            else if (f == "result") msg.result = value;
            return;
        }
    }
}


void DropAreaWidget::deleteSelectedNode()
{
    auto item = m_tree->currentItem();
    if (!item) return;

    if (QMessageBox::question(this,"确认","确认删除该节点？") != QMessageBox::Yes)
        return;

    // ==========================
    // 删除前 取出节点名称 = code
    // ==========================
    QString nodeCode = item->text(1);  //  这才是真正的 code
    QString path = getItemPath(item);
    saveDeleteState(item);

    // 删除UI
    delete item;
    item = nullptr;

    static_cast<DropTree*>(m_tree)->refreshTreeNumbers();

    // ==========================
    // 用 nodeCode 匹配删除
    // ==========================
    auto& root = DataManager::instance()->getRoot();
    for (auto it = root.data.begin(); it != root.data.end(); ) {
        if (it->code == nodeCode) {  //  永远正确
            it = root.data.erase(it);
        } else {
            ++it;
        }
    }

    // 清空UI
    m_nodeNameLabel->setText("未选中节点");
    m_valueEdit->clear();

    // 刷新预览（现在必消失！）
    refreshJsonPreview();
}
void DropAreaWidget::exportJson()
{
    DataManager::instance()->saveJsonFile();
    refreshJsonPreview(); // 导出后也刷新
}

void DropAreaWidget::undoLastAction()
{
    if (m_undoStack.isEmpty()) { QMessageBox::information(this,"提示","无操作可撤销"); return; }
    auto act = m_undoStack.last();
    m_undoStack.pop_back();

    if (act.type == Drop) {
        auto parent = getItemByPath(act.parentPath);
        for (int i=0;i<act.texts.size();++i) {
            if (parent) delete parent->takeChild(act.index+i);
            else delete m_tree->takeTopLevelItem(act.index+i);
        }
    } else if (act.type == Delete) {
        auto parent = getItemByPath(act.parentPath);
        auto item = new QTreeWidgetItem;
        item->setText(1, act.texts[0]);
        if (parent) parent->insertChild(act.index, item);
        else m_tree->insertTopLevelItem(act.index, item);
    } else if (act.type == EditValue) {
        auto item = getItemByPath(act.parentPath);
        if (item) {
            item->setText(2, act.oldValue);
            m_valueEdit->setText(act.oldValue);
            updateDataManagerByPath(act.parentPath, act.oldValue);
        }
    }

    static_cast<DropTree*>(m_tree)->refreshTreeNumbers();
    refreshJsonPreview(); // 撤销后也刷新
}

QString DropAreaWidget::getItemPath(QTreeWidgetItem* item)
{
    if (!item) return "";
    QString path = item->text(1);
    while (item->parent()) {
        item = item->parent();
        path = item->text(1) + "/" + path;
    }
    return path;
}

QTreeWidgetItem* DropAreaWidget::getItemByPath(const QString& path)
{
    if (path.isEmpty()) return nullptr;
    auto parts = path.split('/');
    QTreeWidgetItem* cur = nullptr;

    for (int i=0;i<m_tree->topLevelItemCount();++i) {
        if (m_tree->topLevelItem(i)->text(1) == parts[0]) {
            cur = m_tree->topLevelItem(i);
            break;
        }
    }
    if (!cur) return nullptr;

    for (int i=1;i<parts.size();++i) {
        bool ok = false;
        for (int k=0;k<cur->childCount();++k) {
            if (cur->child(k)->text(1) == parts[i]) {
                cur = cur->child(k);
                ok = true;
                break;
            }
        }
        if (!ok) return nullptr;
    }
    return cur;
}

void DropAreaWidget::saveDropState(const QStringList& t, QTreeWidgetItem* p, int i)
{
    UndoAction act;
    act.type = Drop;
    act.texts = t;
    act.parentPath = getItemPath(p);
    act.index = i;
    m_undoStack.append(act);
}

void DropAreaWidget::saveDeleteState(QTreeWidgetItem* item)
{
    UndoAction act;
    act.type = Delete;
    act.texts << item->text(1);
    act.parentPath = getItemPath(item->parent());
    act.index = item->parent() ? item->parent()->indexOfChild(item)
                              : m_tree->indexOfTopLevelItem(item);
    m_undoStack.append(act);
}

void DropAreaWidget::saveEditState(QTreeWidgetItem* item, const QString& oldValue, const QString& newValue)
{
    UndoAction act;
    act.type = EditValue;
    act.parentPath = getItemPath(item);
    act.oldValue = oldValue;
    act.newValue = newValue;
    m_undoStack.append(act);
}
