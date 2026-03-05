#include "navlistview.h"
#include "qfontdatabase.h"
#include "qfile.h"
#include "qpainter.h"
#include "qdebug.h"

NavDelegate::NavDelegate(QObject *parent) : QStyledItemDelegate(parent)
{
    nav = (NavListView *)parent;
}

NavDelegate::~NavDelegate()
{

}

QSize NavDelegate::sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    NavModel::TreeNode *node = (NavModel::TreeNode *)index.data(Qt::UserRole).toULongLong();

    //设置不同的高度
    QSize size(50, nav->getParentHeight());
    if (node->level == 2) {
        size.setHeight(nav->getChildHeight());
    } else if (node->level == 3) {
        size.setHeight(nav->getGrandChildHeight()); // 需要添加这个方法
    }
    return size;
}

void NavDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    painter->setRenderHint(QPainter::Antialiasing);
    NavModel::TreeNode *node = (NavModel::TreeNode *)index.data(Qt::UserRole).toULongLong();

    // 定义变量存储区域
    QRect optionRect = option.rect;
    int x = optionRect.x();
    int y = optionRect.y();
    int width = optionRect.width();
    int height = optionRect.height();

    int fontSize = nav->getParentFontSize();

    // 根据节点级别设置不同的样式
    bool parent = (node->level == 1);
    bool child = (node->level == 2);
    bool grandChild = (node->level == 3);

    // 根据不同的状态设置不同的颜色
    QColor bgColor, textColor, tipBgColor, tipTextColor, iconColor;
    if (option.state & QStyle::State_Selected) {
        if (parent) {
            bgColor = nav->getParentBgSelectedColor();
            textColor = nav->getParentTextSelectedColor();
            tipBgColor = nav->getParentTextSelectedColor();
            tipTextColor = nav->getParentBgSelectedColor();
            iconColor = nav->getParentTextSelectedColor();
        } else if (child) {
            bgColor = nav->getChildBgSelectedColor();
            textColor = nav->getChildTextSelectedColor();
            tipBgColor = nav->getChildTextSelectedColor();
            tipTextColor = nav->getChildBgSelectedColor();
            iconColor = nav->getChildTextSelectedColor();
        } else if (grandChild) {
            bgColor = nav->getGrandChildBgSelectedColor();
            textColor = nav->getGrandChildTextSelectedColor();
            tipBgColor = nav->getGrandChildTextSelectedColor();
            tipTextColor = nav->getGrandChildBgSelectedColor();
            iconColor = nav->getGrandChildTextSelectedColor();
        }
    } else if (option.state & QStyle::State_MouseOver) {
        if (parent) {
            bgColor = nav->getParentBgHoverColor();
            textColor = nav->getParentTextHoverColor();
            tipBgColor = nav->getParentTextSelectedColor();
            tipTextColor = nav->getParentBgSelectedColor();
            iconColor = nav->getParentTextHoverColor();
        } else if (child) {
            bgColor = nav->getChildBgHoverColor();
            textColor = nav->getChildTextHoverColor();
            tipBgColor = nav->getChildTextSelectedColor();
            tipTextColor = nav->getChildBgSelectedColor();
            iconColor = nav->getChildTextHoverColor();
        } else if (grandChild) {
            bgColor = nav->getGrandChildBgHoverColor();
            textColor = nav->getGrandChildTextHoverColor();
            tipBgColor = nav->getGrandChildTextSelectedColor();
            tipTextColor = nav->getGrandChildBgSelectedColor();
            iconColor = nav->getGrandChildTextHoverColor();
        }
    } else {
        if (parent) {
            bgColor = nav->getParentBgNormalColor();
            textColor = nav->getParentTextNormalColor();
            tipBgColor = nav->getParentBgSelectedColor();
            tipTextColor = nav->getParentTextSelectedColor();
            iconColor = nav->getParentTextNormalColor();
        } else if (child) {
            bgColor = nav->getChildBgNormalColor();
            textColor = nav->getChildTextNormalColor();
            tipBgColor = nav->getChildBgSelectedColor();
            tipTextColor = nav->getChildTextSelectedColor();
            iconColor = nav->getChildTextNormalColor();
        } else if (grandChild) {
            bgColor = nav->getGrandChildBgNormalColor();
            textColor = nav->getGrandChildTextNormalColor();
            tipBgColor = nav->getGrandChildBgSelectedColor();
            tipTextColor = nav->getGrandChildTextSelectedColor();
            iconColor = nav->getGrandChildTextNormalColor();
        }
    }

    // 绘制背景
    painter->fillRect(optionRect, bgColor);

    // 绘制线条
    int lineWidth = nav->getLineWidth();
    if ((child || grandChild) && nav->getLineVisible() && lineWidth > 0) {
        if ((option.state & QStyle::State_Selected) || (option.state & QStyle::State_MouseOver)) {
            float offset = (float)lineWidth / 2;
            QPointF pointTop(x, y + offset);
            QPointF pointBottom(x, height + y - offset);
            if (!nav->getLineLeft()) {
                pointTop.setX(width);
                pointBottom.setX(width);
            }
            painter->setPen(QPen(nav->getLineColor(), lineWidth));
            painter->drawLine(pointTop, pointBottom);
        }
    }

    // 绘制三角形
    int triangleWidth = nav->getTriangleWidth();
    if ((child || grandChild) && nav->getTriangleVisible() && triangleWidth > 0) {
        if ((option.state & QStyle::State_Selected) || (option.state & QStyle::State_MouseOver)) {
            QFont font = {};
            font.setPixelSize(fontSize + triangleWidth);
            painter->setFont(font);
            painter->setPen(nav->getTriangleColor());
            if (nav->getTriangleLeft()) {
                painter->drawText(optionRect, Qt::AlignLeft | Qt::AlignVCenter, QChar(0xf0da));
            } else {
                painter->drawText(optionRect, Qt::AlignRight | Qt::AlignVCenter, QChar(0xf0d9));
            }
        }
    }

    // 绘制行分隔符
    if (nav->getSeparateVisible()) {
        if (parent || (child && node->last) || (grandChild && node->last)) {
            painter->setPen(QPen(nav->getSeparateColor(), nav->getSeparateHeight()));
            painter->drawLine(QPointF(x, y + height), QPointF(x + width, y + height));
        }
    }

    // 绘制文字
    QString text = node->text;
    if (!text.isEmpty()) {
        int margin = nav->getParentMargin();
        if (child) {
            margin = nav->getChildMargin();
            fontSize = nav->getChildFontSize();
        } else if (grandChild) {
            margin = nav->getGrandChildMargin();
            fontSize = nav->getGrandChildFontSize();
        }

        QRect textRect = optionRect;
        textRect.setWidth(width - margin);
        textRect.setX(x + margin);

        QFont font;
        font.setPixelSize(fontSize);
        painter->setFont(font);
        painter->setPen(textColor);
        painter->drawText(textRect, Qt::AlignLeft | Qt::AlignVCenter, text);
    }

    // 绘制提示信息
    QString tip = node->tip;
    if (nav->getTipVisible() && !tip.isEmpty()) {
        if (tip.toInt() > 0) {
            tip = tip.toInt() > 999 ? "999+" : tip;
        } else if (tip.length() > 2) {
            tip = tip.left(2) + " .";
        }

        int radius = height / 4;
        QRect tipRect = optionRect;
        tipRect.setHeight(radius * 2);
        tipRect.moveCenter(optionRect.center());
        tipRect.setLeft(optionRect.right() - nav->getTipWidth() - 5);
        tipRect.setRight(optionRect.right() - 5);

        QFont font;
        font.setPixelSize(fontSize - 2);
        painter->setFont(font);

        painter->setPen(Qt::NoPen);
        painter->setBrush(tipBgColor);
        painter->drawRoundedRect(tipRect, radius, radius);

        painter->setPen(tipTextColor);
        painter->setBrush(Qt::NoBrush);
        painter->drawText(tipRect, Qt::AlignCenter, tip);
    }

    // 计算绘制图标区域
    QRect iconRect = optionRect;
    if (parent) {
        iconRect.setLeft(nav->getParentIconMargin());
    } else if (child) {
        iconRect.setLeft(nav->getChildIconMargin());
    } else if (grandChild) {
        iconRect.setLeft(nav->getGrandChildIconMargin());
    }

    // 设置图形字体和画笔颜色
    QFont font = {};
    font.setPixelSize(fontSize);
    painter->setFont(font);
    painter->setPen(iconColor);

    // 绘制左侧图标（有子节点才显示）
    if (!node->icon.isNull()) {
        painter->drawText(iconRect, Qt::AlignLeft | Qt::AlignVCenter, node->icon);
    } else if (!node->image.isEmpty()) {
        int size = fontSize;
        int offset = (iconRect.height() - size) / 2;
        QImage img = QImage(node->image);
        img = img.scaled(QSize(size, size), Qt::KeepAspectRatio, Qt::SmoothTransformation);
        painter->drawImage(iconRect.x(), iconRect.y() + offset, img);
    } else if ((parent && !node->children.isEmpty()) || (child && !node->children.isEmpty())) {
        // 只有有子节点时才显示+/-图标
        int icon = node->expand ? 0xf068 : 0xf067; // 展开显示"-"，折叠显示"+"
        painter->drawText(iconRect, Qt::AlignLeft | Qt::AlignVCenter, QChar(icon));
    }
}

NavModel::NavModel(QObject *parent)	: QAbstractListModel(parent)
{

}

NavModel::~NavModel()
{
    for (QList<TreeNode *>::iterator it = treeNode.begin(); it != treeNode.end();) {
        for (QList<TreeNode *>::iterator child = (*it)->children.begin(); child != (*it)->children.end();) {
            delete (*child);
            child = (*it)->children.erase(child);
        }

        delete (*it);
        it = treeNode.erase(it);
    }
}

int NavModel::rowCount(const QModelIndex &parent) const
{
    return listNode.count();
}

QVariant NavModel::data(const QModelIndex &index, int role) const
{
    QVariant v;
    if (!index.isValid()) {
        return v;
    }

    if (index.row() >= listNode.count() || index.row() < 0) {
        return v;
    }

    if (role == Qt::DisplayRole) {
        return listNode.at(index.row()).text;
    } else if (role == Qt::UserRole) {
        return (quint64)(listNode.at(index.row()).treeNode);
    }

    return v;
}

void NavModel::setItems(const QStringList &items)
{
    int count = items.count();
    if (count == 0) {
        return;
    }

    bool ok;
    treeNode.clear();
    listNode.clear();

    //listItem格式: 标题|父节点标题(父节点为空)|是否展开|提示信息|左侧图标
    for (int i = 0; i < count; ++i) {
        QString item = items.at(i);
        QStringList list = item.split("|");
        if (list.count() < 5) {
            continue;
        }

        //逐个取出字符串数据
        QString text = list.at(0);
        QString parentText = list.at(1);
        QString expand = list.at(2);
        QString tip = list.at(3);
        QString icon = list.at(4);

        //将父节点即父节点标题为空的元素加载完毕
        if (parentText.isEmpty()) {
            TreeNode *node = new TreeNode;

            //设置父节点的level为1,是否要打开子节点从参数取
            node->level = 1;
            node->expand = expand.toInt();
            node->last = false;

            //文件存在说明是图片
            if (QFile(icon).exists()) {
                node->image = icon;
            } else {
                node->icon = QChar(icon.toInt(&ok, 16));
            }

            node->text = text;
            node->tip = tip;
            node->parentText = parentText;

            //查找该父节点是否有对应子节点,有则加载
            for (int j = 0; j < count; j++) {
                QString childItem = items.at(j);
                QStringList childList = childItem.split("|");
                if (childList.count() < 5) {
                    continue;
                }

                QString childText = childList.at(0);
                QString childParentText = childList.at(1);
                QString childTip = childList.at(3);
                QString childIcon = childList.at(4);

                //传过来的图标字符串可能以0x打头,要去掉
                childIcon.replace("0x", "");

                //如果当前子节点的父节点名称是上一个节点的名称则归属于该节点
                if (childParentText == text) {
                    TreeNode *childNode = new TreeNode;

                    //设置子节点的level为2,是否要打开子节点设置false,可自行更改从参数取,如果有三级节点的话
                    childNode->level = 2;
                    childNode->expand = false;
                    childNode->last = false;

                    //文件存在说明是图片
                    if (QFile(childIcon).exists()) {
                        childNode->image = childIcon;
                    } else {
                        childNode->icon = QChar(childIcon.toInt(&ok, 16));
                    }

                    childNode->text = childText;
                    childNode->tip = childTip;
                    childNode->parentText = childParentText;

                    // 查找该子节点是否有孙子节点
                    for (int k = 0; k < count; k++) {
                        QString grandChildItem = items.at(k);
                        QStringList grandChildList = grandChildItem.split("|");
                        if (grandChildList.count() < 5) {
                            continue;
                        }

                        QString grandChildText = grandChildList.at(0);
                        QString grandChildParentText = grandChildList.at(1);
                        QString grandChildTip = grandChildList.at(3);
                        QString grandChildIcon = grandChildList.at(4);

                        grandChildIcon.replace("0x", "");

                        if (grandChildParentText == childText) {
                            TreeNode *grandChildNode = new TreeNode;

                            // 设置孙子节点的level为3
                            grandChildNode->level = 3;
                            grandChildNode->expand = false;
                            grandChildNode->last = (k == count - 1);

                            if (QFile(grandChildIcon).exists()) {
                                grandChildNode->image = grandChildIcon;
                            } else {
                                grandChildNode->icon = QChar(grandChildIcon.toInt(&ok, 16));
                            }

                            grandChildNode->text = grandChildText;
                            grandChildNode->tip = grandChildTip;
                            grandChildNode->parentText = grandChildParentText;
                            childNode->children.push_back(grandChildNode);
                        }
                    }

                    node->children.push_back(childNode);
                }
            }
            treeNode.push_back(node);
        }
    }

    beginResetModel();
    endResetModel();
    refreshList();
}

void NavModel::expand(const QModelIndex& index)
{
    if (!index.isValid() || index.row() >= listNode.size()) {
        return;
    }

    TreeNode* node = listNode.at(index.row()).treeNode;
    if (node->children.empty()) {
        return;
    }

    node->expand = !node->expand;
    if (node->expand) {
        // 展开：插入子节点
        beginInsertRows(QModelIndex(), index.row() + 1, index.row() + node->children.size());
        endInsertRows();
    } else {
        // 折叠：移除子节点
        beginRemoveRows(QModelIndex(), index.row() + 1, index.row() + node->children.size());
        endRemoveRows();
    }
    refreshList();
}

/*
void NavModel::refreshList()
{
    listNode.clear();
    for (QList<TreeNode *>::iterator it = treeNode.begin(); it != treeNode.end(); ++it) {
        ListNode node;
        node.text = (*it)->text;
        node.treeNode = *it;

        listNode.push_back(node);
        if ((*it)->expand) {
            continue;
        }

        for (QList<TreeNode *>::iterator child = (*it)->children.begin(); child != (*it)->children.end(); ++child) {
            ListNode node;
            node.text = (*child)->text;
            node.treeNode = *child;
            node.treeNode->last = false;
            listNode.push_back(node);
        }

        if (!listNode.empty()) {
            listNode.back().treeNode->last = true;
        }
    }
}
*/

void NavModel::refreshList()
{
    listNode.clear();
    for (QList<TreeNode *>::iterator it = treeNode.begin(); it != treeNode.end(); ++it) {
        ListNode node;
        node.text = (*it)->text;
        node.treeNode = *it;

        listNode.push_back(node);
        if (!(*it)->expand) {
            continue;
        }

        for (QList<TreeNode *>::iterator child = (*it)->children.begin(); child != (*it)->children.end(); ++child) {
            ListNode node;
            node.text = (*child)->text;
            node.treeNode = *child;
            node.treeNode->last = false;
            listNode.push_back(node);

            // 如果子节点是展开的，添加孙子节点
            if ((*child)->expand) {
                for (QList<TreeNode *>::iterator grandChild = (*child)->children.begin(); grandChild != (*child)->children.end(); ++grandChild) {
                    ListNode node;
                    node.text = (*grandChild)->text;
                    node.treeNode = *grandChild;
                    node.treeNode->last = false;
                    listNode.push_back(node);
                }

                if (!listNode.empty()) {
                    listNode.back().treeNode->last = true;
                }
            }
        }

        if (!listNode.empty()) {
            listNode.back().treeNode->last = true;
        }
    }
}

NavListView::NavListView(QWidget *parent) : QListView(parent)
{
    rightIconVisible = true;
    tipVisible = true;
    tipWidth = 40;

    separateVisible = true;
    separateHeight = 1;
    separateColor = QColor(40, 43, 51);

    lineLeft = true;
    lineVisible = true;
    lineWidth = 6;
    lineColor = QColor(0, 187, 158);

    triangleLeft = false;
    triangleVisible = true;
    triangleWidth = 6;
    triangleColor = QColor(250, 250, 250);

    parentIconMargin = 10;
    parentMargin = 30;
    parentFontSize = 12;
    parentHeight = 35;

    parentBgNormalColor = QColor(57, 61, 73);
    parentBgSelectedColor = QColor(78, 83, 102);
    parentBgHoverColor = QColor(78, 83, 102);

    parentTextNormalColor = QColor(250, 250, 250);
    parentTextSelectedColor = QColor(250, 250, 250);
    parentTextHoverColor = QColor(250, 250, 250);

    childIconMargin = 15;
    childMargin = 35;
    childFontSize = 12;
    childHeight = 30;

    childBgNormalColor = QColor(40, 43, 51);
    childBgSelectedColor = QColor(20, 20, 20);
    childBgHoverColor = QColor(20, 20, 20);

    childTextNormalColor = QColor(180, 180, 180);
    childTextSelectedColor = QColor(250, 250, 250);
    childTextHoverColor = QColor(255, 255, 255);

    expendMode = ExpendMode_SingleClick;

    this->setMouseTracking(true);
    model = new NavModel(this);
    delegate = new NavDelegate(this);
    connect(this, SIGNAL(pressed(QModelIndex)), this, SLOT(pressed(QModelIndex)));
    connect(this, SIGNAL(clicked(QModelIndex)), model, SLOT(expand(QModelIndex)));

    // 孙子节点默认样式
    grandChildHeight = 25;
    grandChildMargin = 45;
    grandChildIconMargin = 20;
    grandChildFontSize = 11;

    grandChildBgNormalColor = QColor(35, 38, 46);
    grandChildBgSelectedColor = QColor(15, 15, 15);
    grandChildBgHoverColor = QColor(15, 15, 15);

    grandChildTextNormalColor = QColor(160, 160, 160);
    grandChildTextSelectedColor = QColor(240, 240, 240);
    grandChildTextHoverColor = QColor(255, 255, 255);

    //设置节点
    QStringList items;
    items.append("主界面||0|正常|");
    items.append("地图监控|主界面|||0xf03e");
    items.append("视频监控|主界面|||0xf03d");
    items.append("设备监控|主界面|||0xf108");
    items.append("系统设置||0||");
    items.append("防区信息|系统设置|||0xf0e8");
    items.append("位置调整|系统设置|||0xf060");
    items.append("地图编辑|系统设置|||0xf03e");
    this->setItems(items.join(","));
}

NavListView::~NavListView()
{
    delete model;
    delete delegate;
}

void NavListView::pressed(const QModelIndex &data)
{
    NavModel::TreeNode *node = (NavModel::TreeNode *)data.data(Qt::UserRole).toULongLong();

    QString text = node->text;
    QString parentText = node->parentText;
    int parentIndex = parentItem.indexOf(parentText);

    //默认没有子节点则父节点为子节点
    int index = parentItem.indexOf(text);
    if (parentIndex >= 0) {
        index = childItem.at(parentIndex).indexOf(text);
    }

    //找出子节点在子节点队列中的索引
    int childIndex = -1;
    for (int i = 0; i < childItem.count(); ++i) {
        QStringList item = childItem.at(i);
        bool ok = false;
        foreach (QString str, item) {
            childIndex++;
            //找到了对应子节点
            if (str == text) {
                ok = true;
                break;
            }
        }

        if (ok) {
            break;
        }
    }

    //如果当前节点是父节点则将子节点索引置为-1
    if (parentIndex == -1) {
        childIndex = -1;
    }

    //当前节点名称+父节点名称
    Q_EMIT pressed(text, parentText);

    //当前节点索引+父节点索引
    Q_EMIT pressed(index, parentIndex);

    //整个子节点中对应的索引
    Q_EMIT pressed(childIndex);

    //qDebug() << text << parentText << index << parentIndex << childIndex;
}

void NavListView::setData(const QStringList &listItems)
{
    model->setItems(listItems);
    this->setModel(model);
    this->setItemDelegate(delegate);
}

QSize NavListView::sizeHint() const
{
    return QSize(200, 300);
}

QSize NavListView::minimumSizeHint() const
{
    return QSize(20, 20);
}

void NavListView::setCurrentRow(int row)
{
    this->setCurrentIndex(model->index(row, 0));
}

void NavListView::updatex()
{
    if (this->isVisible()) {
        this->hide();
        this->show();
    }
}

QString NavListView::getItems() const
{
    return this->items;
}

void NavListView::setItems(const QString &items)
{
    if (this->items != items) {
        this->items = items;
        QStringList item = items.split(",");
        setData(item);

        //将对应的父节点子节点转换为数组,以便用户按下鼠标时候判断
        parentItem.clear();
        childItem.clear();

        int count = item.count();
        for (int i = 0; i < count; ++i) {
            QStringList list = item.at(i).split("|");
            if (list.count() < 5) {
                continue;
            }

            //父节点名称为空则说明是父节点
            QString text = list.at(0);
            QString parentText = list.at(1);
            if (parentText.isEmpty()) {
                //找出该父节点下的所有子节点
                QStringList childs;
                for (int j = 0; j < count; j++) {
                    QStringList childList = item.at(j).split("|");
                    if (childList.count() < 5) {
                        continue;
                    }

                    QString childText = childList.at(0);
                    QString childParentText = childList.at(1);

                    //如果父节点的名称和上一个子节点的名称一致则说明当前节点为其子节点
                    if (childParentText == text) {
                        childs << childText;
                    }
                }

                parentItem << text;
                childItem << childs;
            }
        }

        //qDebug() << parentItem << childItem;
    }
}

bool NavListView::getRightIconVisible() const
{
    return this->rightIconVisible;
}

void NavListView::setRightIconVisible(bool rightIconVisible)
{
    if (this->rightIconVisible != rightIconVisible) {
        this->rightIconVisible = rightIconVisible;
        this->updatex();
    }
}

bool NavListView::getTipVisible() const
{
    return this->tipVisible;
}

void NavListView::setTipVisible(bool tipVisible)
{
    if (this->tipVisible != tipVisible) {
        this->tipVisible = tipVisible;
        this->updatex();
    }
}

int NavListView::getTipWidth() const
{
    return this->tipWidth;
}

void NavListView::setTipWidth(int tipWidth)
{
    if (this->tipWidth != tipWidth) {
        this->tipWidth = tipWidth;
        this->updatex();
    }
}

bool NavListView::getSeparateVisible() const
{
    return this->separateVisible;
}

void NavListView::setSeparateVisible(bool separateVisible)
{
    if (this->separateVisible != separateVisible) {
        this->separateVisible = separateVisible;
        this->updatex();
    }
}

int NavListView::getSeparateHeight() const
{
    return this->separateHeight;
}

void NavListView::setSeparateHeight(int separateHeight)
{
    if (this->separateHeight != separateHeight) {
        this->separateHeight = separateHeight;
        this->updatex();
    }
}

QColor NavListView::getSeparateColor() const
{
    return this->separateColor;
}

void NavListView::setSeparateColor(const QColor &separateColor)
{
    if (this->separateColor != separateColor) {
        this->separateColor = separateColor;
        this->updatex();
    }
}

bool NavListView::getLineLeft() const
{
    return this->lineLeft;
}

void NavListView::setLineLeft(bool lineLeft)
{
    if (this->lineLeft != lineLeft) {
        this->lineLeft = lineLeft;
        this->updatex();
    }
}

bool NavListView::getLineVisible() const
{
    return this->lineVisible;
}

void NavListView::setLineVisible(bool lineVisible)
{
    if (this->lineVisible != lineVisible) {
        this->lineVisible = lineVisible;
        this->updatex();
    }
}

int NavListView::getLineWidth() const
{
    return this->lineWidth;
}

void NavListView::setLineWidth(int lineWidth)
{
    if (this->lineWidth != lineWidth) {
        this->lineWidth = lineWidth;
        this->updatex();
    }
}

QColor NavListView::getLineColor() const
{
    return this->lineColor;
}

void NavListView::setLineColor(const QColor &lineColor)
{
    if (this->lineColor != lineColor) {
        this->lineColor = lineColor;
        this->updatex();
    }
}

bool NavListView::getTriangleLeft() const
{
    return this->triangleLeft;
}

void NavListView::setTriangleLeft(bool triangleLeft)
{
    if (this->triangleLeft != triangleLeft) {
        this->triangleLeft = triangleLeft;
        this->updatex();
    }
}

bool NavListView::getTriangleVisible() const
{
    return this->triangleVisible;
}

void NavListView::setTriangleVisible(bool triangleVisible)
{
    if (this->triangleVisible != triangleVisible) {
        this->triangleVisible = triangleVisible;
        this->updatex();
    }
}

int NavListView::getTriangleWidth() const
{
    return this->triangleWidth;
}

void NavListView::setTriangleWidth(int triangleWidth)
{
    if (this->triangleWidth != triangleWidth) {
        this->triangleWidth = triangleWidth;
        this->updatex();
    }
}

QColor NavListView::getTriangleColor() const
{
    return this->triangleColor;
}

void NavListView::setTriangleColor(const QColor &triangleColor)
{
    if (this->triangleColor != triangleColor) {
        this->triangleColor = triangleColor;
        this->updatex();
    }
}

int NavListView::getParentIconMargin() const
{
    return this->parentIconMargin;
}

void NavListView::setParentIconMargin(int parentIconMargin)
{
    if (this->parentIconMargin != parentIconMargin) {
        this->parentIconMargin = parentIconMargin;
        this->updatex();
    }
}

int NavListView::getParentMargin() const
{
    return this->parentMargin;
}

void NavListView::setParentMargin(int parentMargin)
{
    if (this->parentMargin != parentMargin) {
        this->parentMargin = parentMargin;
        this->updatex();
    }
}

int NavListView::getParentFontSize() const
{
    return this->parentFontSize;
}

void NavListView::setParentFontSize(int parentFontSize)
{
    if (this->parentFontSize != parentFontSize) {
        this->parentFontSize = parentFontSize;
        this->updatex();
    }
}

int NavListView::getParentHeight() const
{
    return this->parentHeight;
}

void NavListView::setParentHeight(int parentHeight)
{
    if (this->parentHeight != parentHeight) {
        this->parentHeight = parentHeight;
        this->updatex();
    }
}

QColor NavListView::getParentBgNormalColor() const
{
    return this->parentBgNormalColor;
}

void NavListView::setParentBgNormalColor(const QColor &parentBgNormalColor)
{
    if (this->parentBgNormalColor != parentBgNormalColor) {
        this->parentBgNormalColor = parentBgNormalColor;
        this->updatex();
    }
}

QColor NavListView::getParentBgSelectedColor() const
{
    return this->parentBgSelectedColor;
}

void NavListView::setParentBgSelectedColor(const QColor &parentBgSelectedColor)
{
    if (this->parentBgSelectedColor != parentBgSelectedColor) {
        this->parentBgSelectedColor = parentBgSelectedColor;
        this->updatex();
    }
}

QColor NavListView::getParentBgHoverColor() const
{
    return this->parentBgHoverColor;
}

void NavListView::setParentBgHoverColor(const QColor &parentBgHoverColor)
{
    if (this->parentBgHoverColor != parentBgHoverColor) {
        this->parentBgHoverColor = parentBgHoverColor;
        this->updatex();
    }
}

QColor NavListView::getParentTextNormalColor() const
{
    return this->parentTextNormalColor;
}

void NavListView::setParentTextNormalColor(const QColor &parentTextNormalColor)
{
    if (this->parentTextNormalColor != parentTextNormalColor) {
        this->parentTextNormalColor = parentTextNormalColor;
        this->updatex();
    }
}

QColor NavListView::getParentTextSelectedColor() const
{
    return this->parentTextSelectedColor;
}

void NavListView::setParentTextSelectedColor(const QColor &parentTextSelectedColor)
{
    if (this->parentTextSelectedColor != parentTextSelectedColor) {
        this->parentTextSelectedColor = parentTextSelectedColor;
        this->updatex();
    }
}

QColor NavListView::getParentTextHoverColor() const
{
    return this->parentTextHoverColor;
}

void NavListView::setParentTextHoverColor(const QColor &parentTextHoverColor)
{
    if (this->parentTextHoverColor != parentTextHoverColor) {
        this->parentTextHoverColor = parentTextHoverColor;
        this->updatex();
    }
}

int NavListView::getChildIconMargin() const
{
    return this->childIconMargin;
}

void NavListView::setChildIconMargin(int childIconMargin)
{
    if (this->childIconMargin != childIconMargin) {
        this->childIconMargin = childIconMargin;
        this->updatex();
    }
}

int NavListView::getChildMargin() const
{
    return this->childMargin;
}

void NavListView::setChildMargin(int childMargin)
{
    if (this->childMargin != childMargin) {
        this->childMargin = childMargin;
        this->updatex();
    }
}

int NavListView::getChildFontSize() const
{
    return this->childFontSize;
}

void NavListView::setChildFontSize(int childFontSize)
{
    if (this->childFontSize != childFontSize) {
        this->childFontSize = childFontSize;
        this->updatex();
    }
}


int NavListView::getChildHeight() const
{
    return this->childHeight;
}

void NavListView::setChildHeight(int childHeight)
{
    if (this->childHeight != childHeight) {
        this->childHeight = childHeight;
        this->updatex();
    }
}

QColor NavListView::getChildBgNormalColor() const
{
    return this->childBgNormalColor;
}

void NavListView::setChildBgNormalColor(const QColor &childBgNormalColor)
{
    if (this->childBgNormalColor != childBgNormalColor) {
        this->childBgNormalColor = childBgNormalColor;
        this->updatex();
    }
}

QColor NavListView::getChildBgSelectedColor() const
{
    return this->childBgSelectedColor;
}

void NavListView::setChildBgSelectedColor(const QColor &childBgSelectedColor)
{
    if (this->childBgSelectedColor != childBgSelectedColor) {
        this->childBgSelectedColor = childBgSelectedColor;
        this->updatex();
    }
}

QColor NavListView::getChildBgHoverColor() const
{
    return this->childBgHoverColor;
}

void NavListView::setChildBgHoverColor(const QColor &childBgHoverColor)
{
    if (this->childBgHoverColor != childBgHoverColor) {
        this->childBgHoverColor = childBgHoverColor;
        this->updatex();
    }
}

QColor NavListView::getChildTextNormalColor() const
{
    return this->childTextNormalColor;
}

void NavListView::setChildTextNormalColor(const QColor &childTextNormalColor)
{
    if (this->childTextNormalColor != childTextNormalColor) {
        this->childTextNormalColor = childTextNormalColor;
        this->updatex();
    }
}

QColor NavListView::getChildTextSelectedColor() const
{
    return this->childTextSelectedColor;
}

void NavListView::setChildTextSelectedColor(const QColor &childTextSelectedColor)
{
    if (this->childTextSelectedColor != childTextSelectedColor) {
        this->childTextSelectedColor = childTextSelectedColor;
        this->updatex();
    }
}

QColor NavListView::getChildTextHoverColor() const
{
    return this->childTextHoverColor;
}

void NavListView::setChildTextHoverColor(const QColor &childTextHoverColor)
{
    if (this->childTextHoverColor != childTextHoverColor) {
        this->childTextHoverColor = childTextHoverColor;
        this->updatex();
    }
}

NavListView::ExpendMode NavListView::getExpendMode() const
{
    return this->expendMode;
}

void NavListView::setExpendMode(const NavListView::ExpendMode &expendMode)
{
    if (this->expendMode != expendMode) {
        this->expendMode = expendMode;
        if (expendMode == ExpendMode_SingleClick) {
            disconnect(this, SIGNAL(doubleClicked(QModelIndex)), model, SLOT(expand(QModelIndex)));
            connect(this, SIGNAL(clicked(QModelIndex)), model, SLOT(expand(QModelIndex)));
        } else if (expendMode == ExpendMode_DoubleClick) {
            disconnect(this, SIGNAL(clicked(QModelIndex)), model, SLOT(expand(QModelIndex)));
            connect(this, SIGNAL(doubleClicked(QModelIndex)), model, SLOT(expand(QModelIndex)));
        } else if (expendMode == ExpendMode_NoClick) {
            disconnect(this, SIGNAL(clicked(QModelIndex)), model, SLOT(expand(QModelIndex)));
            disconnect(this, SIGNAL(doubleClicked(QModelIndex)), model, SLOT(expand(QModelIndex)));
        }
    }
}

// 孙子节点高度
int NavListView::getGrandChildHeight() const {
    return this->grandChildHeight;
}

void NavListView::setGrandChildHeight(int height) {
    if (this->grandChildHeight != height) {
        this->grandChildHeight = height;
        this->updatex();
    }
}

// 孙子节点边距
int NavListView::getGrandChildMargin() const {
    return this->grandChildMargin;
}

void NavListView::setGrandChildMargin(int margin) {
    if (this->grandChildMargin != margin) {
        this->grandChildMargin = margin;
        this->updatex();
    }
}

// 孙子节点图标边距
int NavListView::getGrandChildIconMargin() const {
    return this->grandChildIconMargin;
}

void NavListView::setGrandChildIconMargin(int margin) {
    if (this->grandChildIconMargin != margin) {
        this->grandChildIconMargin = margin;
        this->updatex();
    }
}

// 孙子节点字体大小
int NavListView::getGrandChildFontSize() const {
    return this->grandChildFontSize;
}

void NavListView::setGrandChildFontSize(int size) {
    if (this->grandChildFontSize != size) {
        this->grandChildFontSize = size;
        this->updatex();
    }
}

// 孙子节点背景颜色
QColor NavListView::getGrandChildBgNormalColor() const {
    return this->grandChildBgNormalColor;
}

void NavListView::setGrandChildBgNormalColor(const QColor &color) {
    if (this->grandChildBgNormalColor != color) {
        this->grandChildBgNormalColor = color;
        this->updatex();
    }
}

QColor NavListView::getGrandChildBgSelectedColor() const {
    return this->grandChildBgSelectedColor;
}

void NavListView::setGrandChildBgSelectedColor(const QColor &color) {
    if (this->grandChildBgSelectedColor != color) {
        this->grandChildBgSelectedColor = color;
        this->updatex();
    }
}

QColor NavListView::getGrandChildBgHoverColor() const {
    return this->grandChildBgHoverColor;
}

void NavListView::setGrandChildBgHoverColor(const QColor &color) {
    if (this->grandChildBgHoverColor != color) {
        this->grandChildBgHoverColor = color;
        this->updatex();
    }
}

// 孙子节点文字颜色
QColor NavListView::getGrandChildTextNormalColor() const {
    return this->grandChildTextNormalColor;
}

void NavListView::setGrandChildTextNormalColor(const QColor &color) {
    if (this->grandChildTextNormalColor != color) {
        this->grandChildTextNormalColor = color;
        this->updatex();
    }
}

QColor NavListView::getGrandChildTextSelectedColor() const {
    return this->grandChildTextSelectedColor;
}

void NavListView::setGrandChildTextSelectedColor(const QColor &color) {
    if (this->grandChildTextSelectedColor != color) {
        this->grandChildTextSelectedColor = color;
        this->updatex();
    }
}

QColor NavListView::getGrandChildTextHoverColor() const {
    return this->grandChildTextHoverColor;
}

void NavListView::setGrandChildTextHoverColor(const QColor &color) {
    if (this->grandChildTextHoverColor != color) {
        this->grandChildTextHoverColor = color;
        this->updatex();
    }
}
