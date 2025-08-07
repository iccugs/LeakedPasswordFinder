#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QNetworkAccessManager>
#include "json.hpp"  // Include the JSON library
#include <QStack>
#include <qtablewidget.h>

enum ActionType {
    InsertRow,
    DeleteRow,
    EditCell,
    Paste,
    EmptyRow,
    Cut
};

struct TableAction {
    ActionType type;
    int row;  // Row for single cell actions
    int column;  // Column for single cell actions
    QString oldValue;  // Original value for undo
    QString newValue;  // New value for redo
    QList<QTableWidgetSelectionRange> selectedRanges;  // Store selection ranges for multi-cell actions like Cut
};

using json = nlohmann::json;  // Alias for nlohmann::json

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

protected:
    // Override the paintEvent method for custom background painting
    void paintEvent(QPaintEvent *event) override;

private slots:
    void showContextMenu(const QPoint &pos);
    void deleteSelectedRows();
    void emptySelectedRows();
    void cutSelectedCells();
    void copySelectedCells();
    void pasteFromClipboard();
    void insertRows();
    void findInTable();
    void undoAction();
    void redoAction();
    void onSubmit();
    void clearTable();
    void onNetworkReply(QNetworkReply *reply);
    void openFile();
    void saveFile();
    void exitApplication();
    void showInstructions();
    void aboutApplication();
    void onCellChanged(QTableWidgetItem *item);

    // Helper functions
    void recordEditAction(int row, int column, const QString &oldValue, const QString &newValue);

private:
    Ui::MainWindow *ui;
    QNetworkAccessManager *networkManager;
    json jsonData;  // Member variable to store JSON data

    QStack<TableAction> actionStack;
    QStack<TableAction> redoStack;
};

#endif // MAINWINDOW_H
