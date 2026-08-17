#include "PreviewMainWindow.h"

#include "ui_MainWindow.h"

#include <QAction>
#include <QAbstractItemView>
#include <QApplication>
#include <QDockWidget>
#include <QEvent>
#include <QKeySequence>
#include <QFrame>
#include <QGroupBox>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QList>
#include <QListWidget>
#include <QPoint>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRubberBand>
#include <QScrollArea>
#include <QRect>
#include <QShortcut>
#include <QSignalBlocker>
#include <QSplitter>
#include <QStatusBar>
#include <QStringList>
#include <QTextBrowser>
#include <QTimer>
#include <QVariant>
#include <QToolButton>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QVBoxLayout>

#include <algorithm>

namespace {
QGroupBox* makeCard(const QString& title, const QStringList& items, QWidget* parent)
{
    auto* box = new QGroupBox(title, parent);
    auto* layout = new QVBoxLayout(box);

    auto* text = new QLabel(box);
    text->setWordWrap(true);
    text->setTextFormat(Qt::RichText);

    QString html = QStringLiteral("<ul style='margin-top: 0;'>");
    for (const auto& item : items) {
        html += QStringLiteral("<li>%1</li>").arg(item.toHtmlEscaped());
    }
    html += QStringLiteral("</ul>");

    text->setText(html);
    layout->addWidget(text);
    return box;
}

QString prettyObjectName(QObject* object)
{
    if (!object) {
        return QStringLiteral("<null>");
    }
    const auto name = object->objectName();
    return name.isEmpty() ? QStringLiteral("<empty>") : name;
}

QString prettyObjectLabel(QObject* object)
{
    if (!object) {
        return QStringLiteral("<null>");
    }
    return QStringLiteral("%1  [%2]").arg(QString::fromLatin1(object->metaObject()->className()), prettyObjectName(object));
}

}  // namespace

PreviewMainWindow::PreviewMainWindow(QWidget* parent) : QMainWindow(parent), ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    setWindowTitle(tr("PrismLauncher UI Preview"));
    resize(1200, 760);

    setupToolbarPreviewState();
    setupStaticPreviewContent();
    setupInspector();
    setupNoopActions();

    statusBar()->showMessage(tr("UI preview mode: only the interface is rendered; launcher logic is not loaded."));

    qApp->installEventFilter(this);
}

PreviewMainWindow::~PreviewMainWindow()
{
    if (qApp) {
        qApp->removeEventFilter(this);
    }
    delete ui;
}

bool PreviewMainWindow::eventFilter(QObject* obj, QEvent* ev)
{
    if (m_pickMode) {
        if (ev->type() == QEvent::MouseButtonPress || ev->type() == QEvent::MouseButtonDblClick) {
            if (auto* widget = qobject_cast<QWidget*>(obj); widget && widget != m_highlightBand && !isInInspectorSubtree(widget)) {
                inspectObject(widget);
                setPickMode(false);
                return true;
            }
        }

        if (ev->type() == QEvent::KeyPress) {
            auto* key = static_cast<QKeyEvent*>(ev);
            if (key->key() == Qt::Key_Escape) {
                setPickMode(false);
                return true;
            }
        }
    }

    if (obj == m_selectedObject.data()) {
        switch (ev->type()) {
            case QEvent::Move:
            case QEvent::Resize:
            case QEvent::Show:
            case QEvent::Hide:
            case QEvent::LayoutRequest:
            case QEvent::StyleChange:
                QTimer::singleShot(0, this, [this] { updateInspectorHighlight(); });
                break;
            default:
                break;
        }
    }

    return QMainWindow::eventFilter(obj, ev);
}

void PreviewMainWindow::setupToolbarPreviewState()
{
    ui->mainToolBar->setVisible(true);
    ui->newsToolBar->setVisible(true);
    ui->instanceToolBar->setVisible(true);
    ui->statusBar->setVisible(true);

    ui->actionToggleStatusBar->setChecked(true);
    ui->actionLockToolbars->setChecked(false);
}

void PreviewMainWindow::setupStaticPreviewContent()
{
    auto* splitter = new QSplitter(Qt::Horizontal, ui->centralWidget);
    splitter->setObjectName(QStringLiteral("previewSplitter"));

    auto* leftPane = new QWidget;
    leftPane->setObjectName(QStringLiteral("previewInstancePane"));
    auto* leftLayout = new QVBoxLayout(leftPane);
    leftLayout->setContentsMargins(16, 16, 12, 16);

    auto* instanceTitle = new QLabel(tr("Instances (placeholder)"), leftPane);
    instanceTitle->setObjectName(QStringLiteral("previewInstanceTitle"));
    instanceTitle->setStyleSheet(QStringLiteral("font-size: 16px; font-weight: 600;"));
    leftLayout->addWidget(instanceTitle);

    auto* instanceList = new QListWidget(leftPane);
    instanceList->setObjectName(QStringLiteral("previewInstanceList"));
    instanceList->addItems(QStringList{ tr("Vanilla Preview"), tr("Fabric Example"), tr("Modpack Mock"), tr("Testing Profile") });
    instanceList->setCurrentRow(0);
    leftLayout->addWidget(instanceList, 1);

    auto* rightScroll = new QScrollArea;
    rightScroll->setObjectName(QStringLiteral("previewContentScroll"));
    rightScroll->setWidgetResizable(true);
    rightScroll->setFrameShape(QFrame::NoFrame);

    auto* rightPane = new QWidget(rightScroll);
    rightPane->setObjectName(QStringLiteral("previewContentPane"));
    auto* rightLayout = new QVBoxLayout(rightPane);
    rightLayout->setContentsMargins(16, 16, 16, 16);
    rightLayout->setSpacing(14);

    auto* title = new QLabel(tr("Prism Launcher UI-only Preview"), rightPane);
    title->setStyleSheet(QStringLiteral("font-size: 24px; font-weight: 700;"));
    title->setWordWrap(true);
    rightLayout->addWidget(title);

    auto* subtitle = new QLabel(
        tr("This executable reuses the original MainWindow.ui and keeps only enough static widgets to show the launcher shell."),
        rightPane);
    subtitle->setWordWrap(true);
    rightLayout->addWidget(subtitle);

    auto* cardRow = new QWidget(rightPane);
    auto* cardLayout = new QHBoxLayout(cardRow);
    cardLayout->setContentsMargins(0, 0, 0, 0);
    cardLayout->setSpacing(12);

    cardLayout->addWidget(makeCard(tr("Preserved UI"),
                                   QStringList{ tr("Main menu and action layout"), tr("Top and bottom toolbars"),
                                                tr("Right-side WideBar instance toolbar"), tr("Status bar and central view region") },
                                   cardRow));
    cardLayout->addWidget(makeCard(tr("Removed logic"),
                                   QStringList{ tr("No account, network, updater, launch or file operations"),
                                                tr("No Application singleton or instance model"),
                                                tr("Toolbar/menu actions are inert preview actions") },
                                   cardRow));
    rightLayout->addWidget(cardRow);

    auto* notes = new QTextBrowser(rightPane);
    notes->setObjectName(QStringLiteral("previewNotes"));
    notes->setOpenExternalLinks(false);
    notes->setHtml(tr(
        "<h3>Preview notes</h3>"
        "<p>The central area is intentionally static. It replaces the real instance view/model with dummy content so the UI can be tested without any Minecraft launcher backend.</p>"
        "<p>Use this as the baseline for further UI extraction: add one dialog or page at a time, keeping each screen display-only.</p>"));
    rightLayout->addWidget(notes, 1);

    rightScroll->setWidget(rightPane);

    splitter->addWidget(leftPane);
    splitter->addWidget(rightScroll);
    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 3);
    splitter->setSizes(QList<int>{ 320, 880 });

    ui->horizontalLayout->addWidget(splitter);
}

void PreviewMainWindow::setupInspector()
{
    m_inspectorDock = new QDockWidget(tr("Widget Inspector"), this);
    m_inspectorDock->setObjectName(QStringLiteral("widgetInspectorDock"));
    m_inspectorDock->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);
    m_inspectorDock->setFeatures(QDockWidget::DockWidgetClosable | QDockWidget::DockWidgetMovable);
    m_inspectorDock->setMinimumWidth(360);

    auto* panel = new QWidget(m_inspectorDock);
    auto* layout = new QVBoxLayout(panel);
    layout->setContentsMargins(8, 8, 8, 8);
    layout->setSpacing(8);

    auto* controls = new QHBoxLayout();
    controls->setContentsMargins(0, 0, 0, 0);

    auto* refreshButton = new QPushButton(tr("Refresh"), panel);
    refreshButton->setObjectName(QStringLiteral("inspectorRefreshButton"));
    auto* pickButton = new QToolButton(panel);
    pickButton->setObjectName(QStringLiteral("inspectorPickButton"));
    pickButton->setText(tr("Pick widget"));
    pickButton->setCheckable(true);
    m_pickButton = pickButton;

    controls->addWidget(refreshButton);
    controls->addWidget(pickButton);
    controls->addStretch(1);
    layout->addLayout(controls);

    auto* hint = new QLabel(tr("Click a widget in the preview, or select it from the tree. The objectName is the closest Qt equivalent to HTML id."), panel);
    hint->setWordWrap(true);
    layout->addWidget(hint);

    m_inspectorTree = new QTreeWidget(panel);
    m_inspectorTree->setObjectName(QStringLiteral("inspectorTree"));
    m_inspectorTree->setColumnCount(2);
    m_inspectorTree->setHeaderLabels(QStringList{ tr("Class"), tr("objectName / id") });
    m_inspectorTree->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_inspectorTree->setSelectionMode(QAbstractItemView::SingleSelection);
    m_inspectorTree->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_inspectorTree->setRootIsDecorated(true);
    m_inspectorTree->setAlternatingRowColors(true);
    m_inspectorTree->setUniformRowHeights(true);
    m_inspectorTree->header()->setStretchLastSection(true);
    m_inspectorTree->header()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_inspectorTree->header()->setSectionResizeMode(1, QHeaderView::Stretch);
    layout->addWidget(m_inspectorTree, 3);

    m_inspectorDetails = new QPlainTextEdit(panel);
    m_inspectorDetails->setObjectName(QStringLiteral("inspectorDetails"));
    m_inspectorDetails->setReadOnly(true);
    m_inspectorDetails->setPlaceholderText(tr("Inspect a widget to see its class, objectName, parent chain and properties."));
    layout->addWidget(m_inspectorDetails, 2);

    m_inspectorDock->setWidget(panel);
    addDockWidget(Qt::RightDockWidgetArea, m_inspectorDock);

    ui->viewMenu->addSeparator();
    ui->viewMenu->addAction(m_inspectorDock->toggleViewAction());

    m_toggleInspectorShortcut = new QShortcut(QKeySequence(QStringLiteral("Ctrl+Shift+I")), this);
    connect(m_toggleInspectorShortcut, &QShortcut::activated, this, [this] {
        m_inspectorDock->setVisible(!m_inspectorDock->isVisible());
    });

    m_pickShortcut = new QShortcut(QKeySequence(QStringLiteral("Ctrl+Shift+C")), this);
    connect(m_pickShortcut, &QShortcut::activated, this, [this] {
        if (m_pickButton) {
            m_pickButton->toggle();
        }
    });

    connect(refreshButton, &QPushButton::clicked, this, &PreviewMainWindow::rebuildInspectorTree);
    connect(pickButton, &QToolButton::toggled, this, &PreviewMainWindow::setPickMode);
    connect(m_inspectorTree, &QTreeWidget::currentItemChanged, this, &PreviewMainWindow::selectObjectFromTree);

    rebuildInspectorTree();
}

void PreviewMainWindow::setupNoopActions()
{
    const auto actions = findChildren<QAction*>();
    for (auto* action : actions) {
        if (!action || action->isSeparator()) {
            continue;
        }

        connect(action, &QAction::triggered, this, [this, action] {
            auto label = action->text();
            label.remove(QLatin1Char('&'));
            if (label.isEmpty()) {
                label = action->objectName();
            }
            statusBar()->showMessage(tr("%1: UI preview only; no business logic is attached.").arg(label), 2500);
        });
    }
}

void PreviewMainWindow::rebuildInspectorTree()
{
    if (!m_inspectorTree) {
        return;
    }

    const auto target = m_selectedObject ? m_selectedObject.data() : static_cast<QObject*>(this);

    m_inspectorTree->clear();
    buildTreeItem(this, nullptr);
    m_inspectorTree->expandToDepth(2);

    if (target && !isInInspectorSubtree(target)) {
        inspectObject(target);
    } else {
        inspectObject(this);
    }
}

void PreviewMainWindow::inspectObject(QObject* object)
{
    if (!object || isInInspectorSubtree(object)) {
        return;
    }

    m_selectedObject = object;

    if (m_inspectorDetails) {
        m_inspectorDetails->setPlainText(describeObject(object));
    }

    updateInspectorHighlight();

    if (!m_inspectorTree) {
        return;
    }

    QTreeWidgetItem* matchedItem = nullptr;
    const auto findItem = [&](auto&& self, QTreeWidgetItem* item) -> QTreeWidgetItem* {
        if (!item) {
            return nullptr;
        }
        if (objectFromTreeItem(item) == object) {
            return item;
        }
        for (int i = 0; i < item->childCount(); ++i) {
            if (auto* found = self(self, item->child(i))) {
                return found;
            }
        }
        return nullptr;
    };

    for (int i = 0; i < m_inspectorTree->topLevelItemCount() && !matchedItem; ++i) {
        matchedItem = findItem(findItem, m_inspectorTree->topLevelItem(i));
    }

    if (matchedItem) {
        QSignalBlocker blocker(m_inspectorTree);
        m_inspectorTree->setCurrentItem(matchedItem);
        m_inspectorTree->scrollToItem(matchedItem);
    }
}

void PreviewMainWindow::selectObjectFromTree(QTreeWidgetItem* current, QTreeWidgetItem* previous)
{
    Q_UNUSED(previous);
    if (!current) {
        return;
    }
    inspectObject(objectFromTreeItem(current));
}

void PreviewMainWindow::setPickMode(bool enabled)
{
    if (m_pickMode == enabled) {
        return;
    }

    if (m_pickButton && m_pickButton->isChecked() != enabled) {
        QSignalBlocker blocker(m_pickButton);
        m_pickButton->setChecked(enabled);
    }

    m_pickMode = enabled;

    if (enabled) {
        qApp->setOverrideCursor(Qt::CrossCursor);
        statusBar()->showMessage(tr("Pick mode on: click any UI element to inspect it."), 3000);
    } else {
        qApp->restoreOverrideCursor();
        statusBar()->showMessage(tr("Pick mode off."), 1500);
    }
}

void PreviewMainWindow::updateInspectorHighlight()
{
    if (!m_highlightBand) {
        m_highlightBand = new QRubberBand(QRubberBand::Rectangle, this);
        m_highlightBand->setObjectName(QStringLiteral("inspectorHighlightBand"));
        m_highlightBand->setStyleSheet(QStringLiteral("border: 2px solid #ff3b30; background: rgba(255, 59, 48, 28);"));
    }

    auto* widget = widgetForObject(m_selectedObject);
    if (!widget || widget == m_inspectorDock || isInInspectorSubtree(widget)) {
        m_highlightBand->hide();
        return;
    }

    const auto globalTopLeft = widget->mapToGlobal(QPoint(0, 0));
    const auto localTopLeft = mapFromGlobal(globalTopLeft);
    const QRect rect(localTopLeft, widget->size());

    if (rect.isEmpty()) {
        m_highlightBand->hide();
        return;
    }

    m_highlightBand->setGeometry(rect.adjusted(-2, -2, 2, 2));
    m_highlightBand->show();
    m_highlightBand->raise();
}

QObject* PreviewMainWindow::objectFromTreeItem(QTreeWidgetItem* item)
{
    if (!item) {
        return nullptr;
    }

    const auto ptr = static_cast<quintptr>(item->data(0, Qt::UserRole).toULongLong());
    return reinterpret_cast<QObject*>(ptr);
}

QTreeWidgetItem* PreviewMainWindow::buildTreeItem(QObject* object, QTreeWidgetItem* parentItem)
{
    if (!object || isInInspectorSubtree(object)) {
        return nullptr;
    }

    if (object == m_highlightBand) {
        return nullptr;
    }

    if (auto* action = qobject_cast<QAction*>(object); action && action->isSeparator()) {
        return nullptr;
    }

    auto* item = parentItem ? new QTreeWidgetItem(parentItem) : new QTreeWidgetItem(m_inspectorTree);
    item->setText(0, QString::fromLatin1(object->metaObject()->className()));
    item->setText(1, prettyObjectName(object));
    item->setData(0, Qt::UserRole, QVariant::fromValue<qulonglong>(reinterpret_cast<qulonglong>(object)));
    item->setToolTip(0, prettyObjectLabel(object));
    item->setToolTip(1, prettyObjectLabel(object));

    for (QObject* child : object->children()) {
        buildTreeItem(child, item);
    }

    return item;
}

QString PreviewMainWindow::describeObject(QObject* object) const
{
    if (!object) {
        return tr("No object selected.");
    }

    QStringList lines;
    lines << QStringLiteral("Class: %1").arg(QString::fromLatin1(object->metaObject()->className()));
    lines << QStringLiteral("objectName: %1").arg(prettyObjectName(object));

    QStringList chain;
    for (QObject* current = object; current; current = current->parent()) {
        chain << prettyObjectLabel(current);
    }
    std::reverse(chain.begin(), chain.end());
    lines << QStringLiteral("Path: %1").arg(chain.join(QStringLiteral(" -> ")));
    lines << QStringLiteral("Child count: %1").arg(object->children().size());

    if (auto* widget = qobject_cast<QWidget*>(object)) {
        const auto topLeft = widget->mapToGlobal(QPoint(0, 0));
        lines << QStringLiteral("Widget: yes");
        lines << QStringLiteral("Visible: %1").arg(widget->isVisible() ? QStringLiteral("true") : QStringLiteral("false"));
        lines << QStringLiteral("Enabled: %1").arg(widget->isEnabled() ? QStringLiteral("true") : QStringLiteral("false"));
        lines << QStringLiteral("Geometry: x=%1 y=%2 w=%3 h=%4")
                      .arg(widget->x())
                      .arg(widget->y())
                      .arg(widget->width())
                      .arg(widget->height());
        lines << QStringLiteral("Global top-left: x=%1 y=%2").arg(topLeft.x()).arg(topLeft.y());
    } else {
        lines << QStringLiteral("Widget: no");
    }

    if (auto* action = qobject_cast<QAction*>(object)) {
        lines << QStringLiteral("Action text: %1").arg(action->text().isEmpty() ? QStringLiteral("<empty>") : action->text());
        lines << QStringLiteral("Shortcut: %1").arg(action->shortcut().toString(QKeySequence::NativeText).isEmpty() ? QStringLiteral("<none>")
                                                                                                                   : action->shortcut().toString(QKeySequence::NativeText));
        lines << QStringLiteral("Checkable: %1").arg(action->isCheckable() ? QStringLiteral("true") : QStringLiteral("false"));
        lines << QStringLiteral("Checked: %1").arg(action->isChecked() ? QStringLiteral("true") : QStringLiteral("false"));
        lines << QStringLiteral("Visible: %1").arg(action->isVisible() ? QStringLiteral("true") : QStringLiteral("false"));
        lines << QStringLiteral("Enabled: %1").arg(action->isEnabled() ? QStringLiteral("true") : QStringLiteral("false"));
    }

    return lines.join(u'\n');
}

QWidget* PreviewMainWindow::widgetForObject(QObject* object) const
{
    for (QObject* current = object; current; current = current->parent()) {
        if (auto* widget = qobject_cast<QWidget*>(current)) {
            return widget;
        }
    }
    return nullptr;
}

bool PreviewMainWindow::isInInspectorSubtree(QObject* object) const
{
    for (QObject* current = object; current; current = current->parent()) {
        if (current == m_inspectorDock) {
            return true;
        }
    }
    return false;
}
