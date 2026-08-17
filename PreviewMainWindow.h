#pragma once

#include <QMainWindow>
#include <QPointer>

class QAction;
class QEvent;
class QDockWidget;
class QObject;
class QPlainTextEdit;
class QString;
class QTreeWidget;
class QTreeWidgetItem;
class QRubberBand;
class QShortcut;
class QToolButton;
class QWidget;

namespace Ui {
class MainWindow;
}

class PreviewMainWindow : public QMainWindow {
    Q_OBJECT

   public:
    explicit PreviewMainWindow(QWidget* parent = nullptr);
    ~PreviewMainWindow() override;

    bool eventFilter(QObject* obj, QEvent* ev) override;

   private:
    void setupStaticPreviewContent();
    void setupToolbarPreviewState();
    void setupNoopActions();
    void setupInspector();

    void rebuildInspectorTree();
    void inspectObject(QObject* object);
    void selectObjectFromTree(QTreeWidgetItem* current, QTreeWidgetItem* previous);
    void setPickMode(bool enabled);
    void updateInspectorHighlight();

    static QObject* objectFromTreeItem(QTreeWidgetItem* item);
    QTreeWidgetItem* buildTreeItem(QObject* object, QTreeWidgetItem* parentItem);
    QString describeObject(QObject* object) const;
    QWidget* widgetForObject(QObject* object) const;
    bool isInInspectorSubtree(QObject* object) const;

   private:
    Ui::MainWindow* ui = nullptr;
    QDockWidget* m_inspectorDock = nullptr;
    QTreeWidget* m_inspectorTree = nullptr;
    QPlainTextEdit* m_inspectorDetails = nullptr;
    QToolButton* m_pickButton = nullptr;
    QShortcut* m_toggleInspectorShortcut = nullptr;
    QShortcut* m_pickShortcut = nullptr;
    QRubberBand* m_highlightBand = nullptr;
    QPointer<QObject> m_selectedObject;
    bool m_pickMode = false;
};
