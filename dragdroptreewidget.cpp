#include "dragdroptreewidget.h"
#include "datamanager.h"
#include <QMimeData>
#include <QDrag>
#include <QDataStream>
#include <QAbstractItemView>

/**
 * @brief 递归序列化节点：将【完整路径 + 子节点数量】写入拖拽数据流
 * @param ds 用于传输的数据流
 * @param item 当前要处理的树节点
 * @note 只传输节点路径结构，不传输真实业务数据，实现界面与数据分离
 */
static void writePathRecursive(QDataStream& ds, QTreeWidgetItem* item) {
    if (!item) return;

    // 拼接节点完整路径（从顶层节点向下拼接，如：data/byt/code）
    QString path;
    for (auto p = item; p; p = p->parent()) {
        path.prepend(p->text(0) + "/");
    }

    // 移除路径末尾多余的斜杠 /
    if (path.endsWith("/"))
        path.chop(1);

    // 写入【节点完整路径】和【子节点数量】到数据流
    ds << path << item->childCount();

    // 递归处理所有子节点，保证结构完整传输
    for (int i = 0; i < item->childCount(); ++i) {
        writePathRecursive(ds, item->child(i));
    }
}

/**
 * @brief 构造函数：初始化可拖拽的树控件
 * @param parent 父窗口
 * @func 设置拖拽模式为【仅允许拖出】，初始化结构体字段树
 */
dragdroptreewidget::dragdroptreewidget(QWidget* parent)
    : QTreeWidget(parent)
{
    setDragEnabled(true);                    // 启用拖拽功能
    setDropIndicatorShown(true);             // 显示拖拽位置指示线
    // 支持 Ctrl/Shift 多选节点
    setSelectionMode(QAbstractItemView::ExtendedSelection);
    // 设置为【仅拖拽】模式：只允许向外拖，不允许拖入
    setDragDropMode(QAbstractItemView::DragOnly);

    // 初始化：构建与JSON结构体完全对应的字段树形菜单
    initTestData();
}

/**
 * @brief 初始化树形菜单结构
 * @note 严格对应 MessageStruct 结构体层级
 *       纯UI展示，不存储真实数据，数据统一由 DataManager 管理
 */
void dragdroptreewidget::initTestData() {
    setColumnCount(1);                       // 仅显示一列：字段名称
    setHeaderLabel("可拖动节点");

    // ==================== 顶层JSON字段 ====================
    QTreeWidgetItem *id     = new QTreeWidgetItem(this, {"id"});
    QTreeWidgetItem *name   = new QTreeWidgetItem(this, {"name"});
    QTreeWidgetItem *data   = new QTreeWidgetItem(this, {"data"});

    // ==================== DataItem 子节点 ====================
    new QTreeWidgetItem(data, {"code"});
    new QTreeWidgetItem(data, {"name"});
    new QTreeWidgetItem(data, {"dataType"});
    new QTreeWidgetItem(data, {"start"});
    new QTreeWidgetItem(data, {"length"});
    new QTreeWidgetItem(data, {"switch_bytbit"});

    // ==================== BytItem 子节点 ====================
    QTreeWidgetItem *byt = new QTreeWidgetItem(data, {"byt"});
    new QTreeWidgetItem(byt, {"code"});
    new QTreeWidgetItem(byt, {"min"});
    new QTreeWidgetItem(byt, {"max"});
    new QTreeWidgetItem(byt, {"unit"});
    new QTreeWidgetItem(byt, {"Offset"});
    new QTreeWidgetItem(byt, {"factor"});
    new QTreeWidgetItem(byt, {"switch_result"});
    new QTreeWidgetItem(byt, {"result"});

    // ==================== BitItem 子节点 ====================
    QTreeWidgetItem *bit = new QTreeWidgetItem(data, {"bit"});
    new QTreeWidgetItem(bit, {"name"});
    new QTreeWidgetItem(bit, {"bit_start"});
    new QTreeWidgetItem(bit, {"bit_length"});

    // ==================== BitMessageItem 子节点 ====================
    QTreeWidgetItem *msg = new QTreeWidgetItem(bit, {"Message"});
    new QTreeWidgetItem(msg, {"code"});
    new QTreeWidgetItem(msg, {"min"});
    new QTreeWidgetItem(msg, {"max"});
    new QTreeWidgetItem(msg, {"unit"});
    new QTreeWidgetItem(msg, {"Offset"});
    new QTreeWidgetItem(msg, {"factor"});
    new QTreeWidgetItem(msg, {"switch_result"});
    new QTreeWidgetItem(msg, {"result"});

    expandAll(); // 默认展开全部节点，方便用户拖放操作
}

/**
 * @brief 重写启动拖拽事件：生成拖拽数据并执行拖拽
 * @param 无需使用默认动作
 * @func 将选中节点的路径结构打包为自定义MIME数据
 */
void dragdroptreewidget::startDrag(Qt::DropActions) {
    // 获取所有选中的节点
    QList<QTreeWidgetItem*> items = selectedItems();
    if (items.isEmpty()) return;

    // 创建数据流，存储节点路径结构
    QByteArray ba;
    QDataStream ds(&ba, QIODevice::WriteOnly);

    // 写入版本号（用于后续兼容扩展） + 选中节点数量
    ds << static_cast<quint8>(1) << items.size();

    // 递归写入所有选中节点及其子节点
    for (auto* item : items) {
        writePathRecursive(ds, item);
    }

    // 封装为MIME数据，使用自定义格式
    QMimeData* mime = new QMimeData;
    mime->setData("application/x-treewidget-items", ba);

    // 启动拖拽（复制模式，不删除原节点）
    QDrag drag(this);
    drag.setMimeData(mime);
    drag.exec(Qt::CopyAction);
}

/**
 * @brief 拖拽移动事件：直接接受，保证拖拽流畅
 */
void dragdroptreewidget::dragMoveEvent(QDragMoveEvent* e) {
    e->accept();
}

/**
 * @brief 放下事件：本控件仅负责拖出，不接收任何外部拖入数据
 */
void dragdroptreewidget::dropEvent(QDropEvent* e) {
    e->ignore();
}
