#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QUrlQuery>
#include "json.hpp"
#include <QMessageBox>
#include <QFileDialog>
#include <QFile>
#include <QTextStream>
#include <QMenu>
#include <QClipboard>
#include <QApplication>
#include <QDialog>
#include <QVBoxLayout>
#include <QLabel>
#include <QInputDialog>
#include <QPainter>
#include <QPixmap>

using json = nlohmann::json;

MainWindow::MainWindow(QWidget *parent) :
    QMainWindow(parent),
    ui(new Ui::MainWindow),
    networkManager(new QNetworkAccessManager(this))
{
    ui->setupUi(this);

    // Make QTableWidget transparent and set style options
    ui->jsonTable->setAlternatingRowColors(true);
    ui->jsonTable->setStyleSheet(R"(
        QTableWidget {
            background: transparent;
            gridline-color: transparent;
        }
        QHeaderView::section {
            background-color: rgba(0, 0, 0, 100);  /* Semi-transparent headers */
        }
        QTableWidget::item {
            background-color: rgba(0, 0, 0, 255);  /* Semi-transparent row background */
        }
        QTableWidget::item:selected {
            background-color: rgba(100, 100, 255, 255); /* Transparent selection color */
        }
    )");

    // Trigger onSubmit() when Enter is pressed in either username or limit input fields
    connect(ui->usernameInput, &QLineEdit::returnPressed, this, &MainWindow::onSubmit);
    connect(ui->limitInput, &QLineEdit::returnPressed, this, &MainWindow::onSubmit);

    // Enable custom context menu for jsonTable, allowing right-click options
    ui->jsonTable->setContextMenuPolicy(Qt::CustomContextMenu);

    // Show context menu on right-click in jsonTable
    connect(ui->jsonTable, &QWidget::customContextMenuRequested, this, &MainWindow::showContextMenu);

    // Delete selected rows in jsonTable when the Delete action is triggered
    connect(ui->actionDelete, &QAction::triggered, this, &MainWindow::deleteSelectedRows);

    // Empty selected rows in jsonTable when the Empty action is triggered
    connect(ui->actionEmpty, &QAction::triggered, this, &MainWindow::emptySelectedRows);

    // Cut selected cells in jsonTable to the clipboard when Cut action is triggered
    connect(ui->actionCut, &QAction::triggered, this, &MainWindow::cutSelectedCells);

    // Copy selected cells in jsonTable to the clipboard when Copy action is triggered
    connect(ui->actionCopy, &QAction::triggered, this, &MainWindow::copySelectedCells);

    // Paste clipboard content into jsonTable when Paste action is triggered
    connect(ui->actionPaste, &QAction::triggered, this, &MainWindow::pasteFromClipboard);

    // Insert rows in jsonTable at the current position when Insert action is triggered
    connect(ui->actionInsert, &QAction::triggered, this, &MainWindow::insertRows);

    // Open the Find dialog to search within jsonTable when Find action is triggered
    connect(ui->actionFind, &QAction::triggered, this, &MainWindow::findInTable);

    // Undo the last action in jsonTable when Undo action is triggered
    connect(ui->actionUndo, &QAction::triggered, this, &MainWindow::undoAction);

    // Redo the last undone action in jsonTable when Redo action is triggered
    connect(ui->actionRedo, &QAction::triggered, this, &MainWindow::redoAction);

    // Trigger onSubmit() when the Submit button is clicked
    connect(ui->submitButton, &QPushButton::clicked, this, &MainWindow::onSubmit);

    // Clear all contents in jsonTable when Clear button is clicked
    connect(ui->clearButton, &QPushButton::clicked, this, &MainWindow::clearTable);

    // Show instructions dialog when Instructions action is triggered
    connect(ui->actionInstructions, &QAction::triggered, this, &MainWindow::showInstructions);

    // Track item changes in jsonTable for undo functionality
    connect(ui->jsonTable, &QTableWidget::itemChanged, this, &MainWindow::onCellChanged);

    // Handle network reply after a request is finished (used for API responses)
    connect(networkManager, &QNetworkAccessManager::finished, this, &MainWindow::onNetworkReply);

    // Open a JSON file and load its content into jsonTable when Open action is triggered
    connect(ui->actionOpen, &QAction::triggered, this, &MainWindow::openFile);

    // Save the current content of jsonTable to a JSON file when Save action is triggered
    connect(ui->actionSave, &QAction::triggered, this, &MainWindow::saveFile);

    // Exit the application when Exit action is triggered
    connect(ui->actionExit, &QAction::triggered, this, &MainWindow::exitApplication);

    // Show about dialog with application information when About action is triggered
    connect(ui->actionAboutApplication, &QAction::triggered, this, &MainWindow::aboutApplication);
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::onSubmit()
{
    QString username = ui->usernameInput->text();
    QString limit = ui->limitInput->text();

    QUrl apiUrl("https://api.proxynova.com/comb");
    QUrlQuery query;
    query.addQueryItem("query", username);
    query.addQueryItem("start", "0");
    query.addQueryItem("limit", limit);
    apiUrl.setQuery(query);

    QNetworkRequest request(apiUrl);
    request.setRawHeader("User-Agent", "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/87.0.4280.88 Safari/537.36");

    networkManager->get(request);
}

void MainWindow::clearTable()
{
    // Clear the contents of the JSON table
    ui->jsonTable->clearContents();
    ui->jsonTable->setRowCount(0); // Reset the number of rows
}

void MainWindow::onNetworkReply(QNetworkReply *reply)
{
    if (reply->error() == QNetworkReply::NoError)
    {
        QByteArray responseBytes = reply->readAll();
        try {
            json jsonResponse = json::parse(responseBytes.toStdString());

            // Check if "lines" exists and is an array
            if (jsonResponse.contains("lines") && jsonResponse["lines"].is_array()) {
                auto lines = jsonResponse["lines"];

                // Check if the table is empty and set up the headers only once
                if (ui->jsonTable->rowCount() == 0) {
                    ui->jsonTable->setColumnCount(2);
                    QStringList headers;
                    headers << "Email" << "Password";
                    ui->jsonTable->setHorizontalHeaderLabels(headers);

                    // Make each column take up half of the table's width
                    ui->jsonTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
                    ui->jsonTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
                }

                // Get the current number of rows in the table
                int currentRowCount = ui->jsonTable->rowCount();

                // Increase the row count to accommodate new data
                ui->jsonTable->setRowCount(currentRowCount + lines.size());

                // Populate rows by splitting each line at the colon
                for (int row = 0; row < lines.size(); ++row) {
                    if (lines[row].is_string()) {
                        QString line = QString::fromStdString(lines[row].get<std::string>());
                        QStringList parts = line.split(':');

                        // Check if we have exactly two parts after splitting
                        if (parts.size() == 2) {
                            ui->jsonTable->setItem(currentRowCount + row, 0, new QTableWidgetItem(parts[0])); // Email
                            ui->jsonTable->setItem(currentRowCount + row, 1, new QTableWidgetItem(parts[1])); // Password
                        } else {
                            // Handle cases where the format is unexpected
                            ui->jsonTable->setItem(currentRowCount + row, 0, new QTableWidgetItem("Invalid format"));
                        }
                    } else {
                        // Handle unexpected non-string types in "lines"
                        ui->jsonTable->setItem(currentRowCount + row, 0, new QTableWidgetItem("Non-string item"));
                    }
                }
            }
            else {
                QMessageBox::critical(this, "Error", "'lines' is missing or not an array in JSON response.");
            }

        } catch (const json::parse_error& e) {
            QMessageBox::critical(this, "Error", "Failed to parse JSON response");
        }
    }
    else
    {
        QString errorMsg = QString("Network Error: %1\n%2")
        .arg(reply->errorString())
            .arg(QString(reply->readAll()));
        QMessageBox::critical(this, "Network Error", errorMsg);
    }
    reply->deleteLater();
}

void MainWindow::deleteSelectedRows()
{
    // Get the selected row ranges
    QList<QTableWidgetSelectionRange> selectedRanges = ui->jsonTable->selectedRanges();
    if (selectedRanges.isEmpty()) {
        QMessageBox::warning(this, "Warning", "No rows selected to delete.");
        return;
    }

    // Iterate through selected ranges in reverse order to avoid shifting issues
    for (int i = selectedRanges.size() - 1; i >= 0; --i) {
        QTableWidgetSelectionRange range = selectedRanges[i];

        // Delete rows from bottom to top within each selected range
        for (int row = range.bottomRow(); row >= range.topRow(); --row) {
            TableAction action;
            action.type = DeleteRow;
            action.row = row;

            // Record the contents of the row for undo functionality
            action.oldValue = "";
            for (int col = 0; col < ui->jsonTable->columnCount(); ++col) {
                QTableWidgetItem *item = ui->jsonTable->item(row, col);
                action.oldValue += item ? item->text() + ";" : ";";
            }

            // Push delete action to the stack for undo functionality
            actionStack.push(action);
            ui->jsonTable->removeRow(row);  // Remove the row entirely
        }
    }
}

void MainWindow::emptySelectedRows()
{
    QList<QTableWidgetSelectionRange> selectedRanges = ui->jsonTable->selectedRanges();
    if (selectedRanges.isEmpty()) {
        QMessageBox::warning(this, "Warning", "No rows selected to empty.");
        return;
    }

    // Loop over the selected ranges and clear content of each selected row
    for (const QTableWidgetSelectionRange &range : selectedRanges) {
        for (int row = range.topRow(); row <= range.bottomRow(); ++row) {
            for (int col = 0; col < ui->jsonTable->columnCount(); ++col) {
                QTableWidgetItem *item = ui->jsonTable->item(row, col);

                // Record the old content for undo
                QString oldValue = item ? item->text() : "";
                QString newValue = "";  // New value is an empty string

                // Create an action and store it in the undo stack
                TableAction action;
                action.type = EmptyRow;
                action.row = row;
                action.column = col;
                action.oldValue = oldValue;
                action.newValue = newValue;
                actionStack.push(action);  // Push the action to the undo stack

                // Clear the cell content
                if (item) {
                    item->setText("");
                } else {
                    ui->jsonTable->setItem(row, col, new QTableWidgetItem(""));
                }
            }
        }
    }

    QMessageBox::information(this, "Empty Rows", "Selected rows have been emptied.");
}

void MainWindow::cutSelectedCells()
{
    QList<QTableWidgetSelectionRange> selectedRanges = ui->jsonTable->selectedRanges();
    if (selectedRanges.isEmpty()) {
        return;  // No selection to cut
    }

    QString cutText;
    TableAction cutAction;
    cutAction.type = Cut;
    cutAction.selectedRanges = selectedRanges;

    // Iterate through the selected ranges and build the cut text
    for (const QTableWidgetSelectionRange &range : selectedRanges) {
        for (int row = range.topRow(); row <= range.bottomRow(); ++row) {
            QStringList rowText;
            for (int col = range.leftColumn(); col <= range.rightColumn(); ++col) {
                QTableWidgetItem *item = ui->jsonTable->item(row, col);
                rowText << (item ? item->text() : ""); // Handle empty cells

                // Store the original cell content for undo
                QString oldValue = item ? item->text() : "";
                cutAction.oldValue += oldValue + ";";

                // Clear the cell after copying its text to rowText
                if (item) {
                    item->setText("");
                }
            }
            cutText += rowText.join("\t") + "\n"; // Use tab as column separator
        }
    }

    // Copy the text to the clipboard
    QClipboard *clipboard = QApplication::clipboard();
    clipboard->setText(cutText.trimmed()); // Remove the trailing newline

    // Push the cut action to the undo stack
    actionStack.push(cutAction);

    QMessageBox::information(this, "Cut", "Selected cells cut to clipboard.");
}

void MainWindow::copySelectedCells()
{
    // Get the selected ranges from the table
    QList<QTableWidgetSelectionRange> selectedRanges = ui->jsonTable->selectedRanges();
    if (selectedRanges.isEmpty()) {
        return;  // No selection to copy
    }

    QString copiedText;

    // Iterate through the selected ranges and build the copied text
    for (const QTableWidgetSelectionRange &range : selectedRanges) {
        for (int row = range.topRow(); row <= range.bottomRow(); ++row) {
            QStringList rowText;
            for (int col = range.leftColumn(); col <= range.rightColumn(); ++col) {
                QTableWidgetItem *item = ui->jsonTable->item(row, col);
                rowText << (item ? item->text() : ""); // Handle empty cells
            }
            copiedText += rowText.join("\t") + "\n"; // Use tab as column separator
        }
    }

    // Copy the text to the clipboard
    QClipboard *clipboard = QApplication::clipboard();
    clipboard->setText(copiedText.trimmed()); // Remove the trailing newline

    QMessageBox::information(this, "Copied", "Selected cells copied to clipboard.");
}

void MainWindow::pasteFromClipboard()
{
    QClipboard *clipboard = QApplication::clipboard();
    QString clipboardText = clipboard->text();

    if (clipboardText.isEmpty()) {
        QMessageBox::warning(this, "Warning", "Clipboard is empty.");
        return;
    }

    // Split the clipboard text into rows and columns
    QStringList rows = clipboardText.split("\n", Qt::SkipEmptyParts);

    // Determine the starting row and column for insertion
    int startRow = (ui->jsonTable->currentRow() != -1) ? ui->jsonTable->currentRow() : 0;
    int startColumn = (ui->jsonTable->currentColumn() != -1) ? ui->jsonTable->currentColumn() : 0;

    // Prepare to insert rows to accommodate new data
    int numRowsToInsert = rows.size();
    for (int i = 0; i < numRowsToInsert; ++i) {
        ui->jsonTable->insertRow(startRow);  // Insert a row at the starting row index each time
    }

    // Adjust the table's column count if necessary
    int maxColumns = 0;
    for (const QString &rowText : rows) {
        maxColumns = std::max(maxColumns, static_cast<int>(rowText.split("\t").size()));
    }

    if (ui->jsonTable->columnCount() < startColumn + maxColumns) {
        ui->jsonTable->setColumnCount(startColumn + maxColumns);
    }

    // Prepare an action to record the paste operation as a group
    TableAction pasteAction;
    pasteAction.type = Paste;
    pasteAction.row = startRow;

    // Populate the inserted rows with clipboard data
    for (int i = 0; i < rows.size(); ++i) {
        QStringList columns = rows[i].split("\t");

        for (int j = 0; j < columns.size() && (startColumn + j) < ui->jsonTable->columnCount(); ++j) {
            int row = startRow + i;
            int col = startColumn + j;

            QTableWidgetItem *oldItem = ui->jsonTable->item(row, col);
            QString oldValue = oldItem ? oldItem->text() : "";

            // Record each cell's previous state in the paste action
            pasteAction.oldValue += oldValue + ";";
            pasteAction.newValue += columns[j] + ";";

            // Set the new item value
            ui->jsonTable->setItem(row, col, new QTableWidgetItem(columns[j]));
        }
    }

    // Push the paste action onto the stack as a grouped operation
    actionStack.push(pasteAction);

    QMessageBox::information(this, "Pasted", "Data pasted from clipboard.");
}

void MainWindow::insertRows()
{
    int currentRow = ui->jsonTable->currentRow();
    if (currentRow == -1) {
        QMessageBox::warning(this, "Insert Rows", "Please select a row where you want to insert new rows.");
        return;
    }

    bool ok;
    int numRows = QInputDialog::getInt(this, "Insert Rows", "Number of rows to insert:", 1, 1, 100, 1, &ok);

    if (ok && numRows > 0) {
        for (int i = 0; i < numRows; ++i) {
            ui->jsonTable->insertRow(currentRow + 1 + i);
            TableAction action;
            action.type = InsertRow;
            action.row = currentRow + 1 + i;
            actionStack.push(action);
        }
    }
}

void MainWindow::findInTable()
{
    // Prompt the user to enter the search term
    bool ok;
    QString searchTerm = QInputDialog::getText(this, "Find", "Enter the text to find:", QLineEdit::Normal, "", &ok);

    if (ok && !searchTerm.isEmpty()) {
        // Clear previous selection
        ui->jsonTable->clearSelection();

        bool found = false;
        for (int row = 0; row < ui->jsonTable->rowCount(); ++row) {
            for (int col = 0; col < ui->jsonTable->columnCount(); ++col) {
                QTableWidgetItem *item = ui->jsonTable->item(row, col);
                if (item && item->text().contains(searchTerm, Qt::CaseInsensitive)) {
                    item->setSelected(true); // Highlight the cell
                    found = true;
                }
            }
        }

        if (!found) {
            QMessageBox::information(this, "Find", "No matches found.");
        }
    }
}

void MainWindow::recordEditAction(int row, int column, const QString &oldValue, const QString &newValue)
{
    redoStack.clear();  // Clear redo stack when a new action is recorded

    TableAction action;
    action.type = EditCell;
    action.row = row;
    action.column = column;
    action.oldValue = oldValue;
    action.newValue = newValue;
    actionStack.push(action);
}

void MainWindow::onCellChanged(QTableWidgetItem *item)
{
    if (item) {
        int row = item->row();
        int column = item->column();
        QString newValue = item->text();

        // Avoid recording duplicate changes by checking the last action
        if (!actionStack.isEmpty() && actionStack.top().type == EditCell) {
            TableAction lastAction = actionStack.top();
            if (lastAction.row == row && lastAction.column == column && lastAction.newValue == newValue) {
                return;
            }
        }

        // Retrieve the old value for undo purposes
        QString oldValue = actionStack.isEmpty() ? "" : item->text();  // Gets the current text before the change

        // Now push the change to the action stack
        recordEditAction(row, column, oldValue, newValue);
    }
}

void MainWindow::undoAction()
{
    if (actionStack.isEmpty()) {
        QMessageBox::information(this, "Undo", "No actions to undo.");
        return;
    }

    TableAction lastAction = actionStack.pop();
    redoStack.push(lastAction);  // Push the undone action to the redo stack

    switch (lastAction.type) {
    case InsertRow: {
        // Undo InsertRow by removing the inserted row
        ui->jsonTable->removeRow(lastAction.row);
        break;
    }

    case EmptyRow: {
        // Restore the original content for each cell in the emptied row
        QTableWidgetItem *item = ui->jsonTable->item(lastAction.row, lastAction.column);
        if (!item) {
            item = new QTableWidgetItem(lastAction.oldValue);
            ui->jsonTable->setItem(lastAction.row, lastAction.column, item);
        } else {
            item->setText(lastAction.oldValue);
        }
        break;
    }

    case DeleteRow: {
        // Undo DeleteRow by re-inserting the row and restoring its contents
        ui->jsonTable->insertRow(lastAction.row);

        QStringList values = lastAction.oldValue.split(";");
        for (int col = 0; col < values.size() && col < ui->jsonTable->columnCount(); ++col) {
            if (!values[col].isEmpty()) {
                QTableWidgetItem *item = new QTableWidgetItem(values[col]);
                ui->jsonTable->setItem(lastAction.row, col, item);
            }
        }
        break;
    }

    case EditCell: {
        // Undo EditCell by setting the cell's text back to oldValue
        QTableWidgetItem *item = ui->jsonTable->item(lastAction.row, lastAction.column);
        if (!item) {
            item = new QTableWidgetItem(lastAction.oldValue);
            ui->jsonTable->setItem(lastAction.row, lastAction.column, item);
        } else {
            item->setText(lastAction.oldValue);
        }
        break;
    }

    case Cut: {
        // Undo the cut by restoring the original content to each affected cell
        QStringList values = lastAction.oldValue.split(";");
        int index = 0;

        for (const QTableWidgetSelectionRange &range : lastAction.selectedRanges) {
            for (int row = range.topRow(); row <= range.bottomRow(); ++row) {
                for (int col = range.leftColumn(); col <= range.rightColumn(); ++col) {
                    QString oldValue = values[index++];
                    if (!oldValue.isEmpty()) {
                        QTableWidgetItem *item = ui->jsonTable->item(row, col);
                        if (!item) {
                            item = new QTableWidgetItem(oldValue);
                            ui->jsonTable->setItem(row, col, item);
                        } else {
                            item->setText(oldValue);
                        }
                    } else {
                        // Clear the cell if oldValue was empty
                        ui->jsonTable->setItem(row, col, nullptr);
                    }
                }
            }
        }
        break;
    }

    case Paste: {
        // Undo Paste by restoring old values to each affected cell
        QStringList oldValues = lastAction.oldValue.split(";");
        int row = lastAction.row;

        for (int i = 0; i < oldValues.size(); ++i) {
            int col = i % ui->jsonTable->columnCount();
            int cellRow = row + (i / ui->jsonTable->columnCount());
            QString oldValue = oldValues[i];
            QTableWidgetItem *item = ui->jsonTable->item(cellRow, col);

            if (!oldValue.isEmpty()) {
                if (!item) {
                    item = new QTableWidgetItem(oldValue);
                    ui->jsonTable->setItem(cellRow, col, item);
                } else {
                    item->setText(oldValue);
                }
            } else {
                // Clear the cell if oldValue was empty
                ui->jsonTable->setItem(cellRow, col, nullptr);
            }
        }
        break;
    }
    }
}

void MainWindow::redoAction()
{
    if (redoStack.isEmpty()) {
        QMessageBox::information(this, "Redo", "No actions to redo.");
        return;
    }

    TableAction lastAction = redoStack.pop();
    actionStack.push(lastAction); // Push the redone action back onto the undo stack

    switch (lastAction.type) {
    case InsertRow: {
        // Redo InsertRow by re-inserting the row
        ui->jsonTable->insertRow(lastAction.row);
        break;
    }

    case EmptyRow: {
        // Re-apply the empty action by setting the cell content to an empty string
        QTableWidgetItem *item = ui->jsonTable->item(lastAction.row, lastAction.column);
        if (!item) {
            item = new QTableWidgetItem();
            ui->jsonTable->setItem(lastAction.row, lastAction.column, item);
        }
        item->setText(lastAction.newValue);  // Set to empty or new value
        break;
    }

    case DeleteRow: {
        // Redo DeleteRow by removing the specified row
        ui->jsonTable->removeRow(lastAction.row);
        break;
    }

    case EditCell: {
        // Re-apply the edit by setting the cell's text to newValue
        QTableWidgetItem *item = ui->jsonTable->item(lastAction.row, lastAction.column);
        if (!item) {
            item = new QTableWidgetItem();
            ui->jsonTable->setItem(lastAction.row, lastAction.column, item);
        }
        item->setText(lastAction.newValue);
        break;
    }

    case Cut: {
        // Redo the cut by clearing the content in each affected cell
        for (const QTableWidgetSelectionRange &range : lastAction.selectedRanges) {
            for (int row = range.topRow(); row <= range.bottomRow(); ++row) {
                for (int col = range.leftColumn(); col <= range.rightColumn(); ++col) {
                    ui->jsonTable->setItem(row, col, nullptr); // Clear cell content by setting to nullptr
                }
            }
        }
        break;
    }

    case Paste: {
        // Re-apply Paste by setting cells to new values
        QStringList newValues = lastAction.newValue.split(";");
        int row = lastAction.row;
        for (int i = 0; i < newValues.size(); ++i) {
            int col = i % ui->jsonTable->columnCount();
            int cellRow = row + (i / ui->jsonTable->columnCount());
            if (!newValues[i].isEmpty()) {
                QTableWidgetItem *item = ui->jsonTable->item(cellRow, col);
                if (!item) {
                    item = new QTableWidgetItem();
                    ui->jsonTable->setItem(cellRow, col, item);
                }
                item->setText(newValues[i]);
            }
        }
        break;
    }
    }
}

void MainWindow::showContextMenu(const QPoint &pos)
{
    QMenu contextMenu(this);

    // Access actions defined in the .ui file and add them to the context menu
    contextMenu.addAction(ui->actionFind);
    contextMenu.addSeparator();  // Add a separator between Find action and Cut
    contextMenu.addAction(ui->actionCut);
    contextMenu.addAction(ui->actionCopy);
    contextMenu.addAction(ui->actionPaste);
    contextMenu.addAction(ui->actionInsert);
    contextMenu.addAction(ui->actionEmpty);
    contextMenu.addAction(ui->actionDelete);
    contextMenu.addSeparator();  // Add a separator between Edit actions and Undo/Redo
    contextMenu.addAction(ui->actionUndo);
    contextMenu.addAction(ui->actionRedo);

    // Display the context menu at the cursor position
    contextMenu.exec(ui->jsonTable->viewport()->mapToGlobal(pos));
}

void MainWindow::openFile()
{
    // Open a file dialog to select a JSON file
    QString fileName = QFileDialog::getOpenFileName(this, "Open JSON File", "", "JSON Files (*.json);;All Files (*.*)");
    if (fileName.isEmpty()) {
        return; // If the user cancels the dialog
    }

    // Read the JSON file
    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::critical(this, "Error", "Failed to open the file.");
        return;
    }

    // Read the contents of the file
    QTextStream in(&file);
    QString fileContent = in.readAll();
    file.close();

    try {
        // Parse the JSON content
        json jsonData = json::parse(fileContent.toStdString());

        // Check if "lines" exists and is an array
        if (jsonData.contains("lines") && jsonData["lines"].is_array()) {
            auto lines = jsonData["lines"];

            // If the table is empty, set up the headers
            if (ui->jsonTable->rowCount() == 0) {
                ui->jsonTable->setColumnCount(2);
                QStringList headers;
                headers << "Email" << "Password";
                ui->jsonTable->setHorizontalHeaderLabels(headers);

                // Make each column take up half of the table's width
                ui->jsonTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
                ui->jsonTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
            }

            // Get the current number of rows in the table
            int currentRowCount = ui->jsonTable->rowCount();

            // Increase the row count to accommodate new data
            ui->jsonTable->setRowCount(currentRowCount + lines.size());

            // Populate rows by splitting each line at the colon
            for (int row = 0; row < lines.size(); ++row) {
                if (lines[row].is_string()) {
                    QString line = QString::fromStdString(lines[row].get<std::string>());
                    QStringList parts = line.split(':');

                    // Check if we have exactly two parts after splitting
                    if (parts.size() == 2) {
                        ui->jsonTable->setItem(currentRowCount + row, 0, new QTableWidgetItem(parts[0])); // Email
                        ui->jsonTable->setItem(currentRowCount + row, 1, new QTableWidgetItem(parts[1])); // Password
                    } else {
                        // Handle cases where the format is unexpected
                        ui->jsonTable->setItem(currentRowCount + row, 0, new QTableWidgetItem("Invalid format"));
                    }
                } else {
                    // Handle unexpected non-string types in "lines"
                    ui->jsonTable->setItem(currentRowCount + row, 0, new QTableWidgetItem("Non-string item"));
                }
            }

            QMessageBox::information(this, "Success", "JSON data appended successfully.");
        }
        else {
            QMessageBox::critical(this, "Error", "'lines' is missing or not an array in JSON file.");
        }

    } catch (const json::parse_error& e) {
        QMessageBox::critical(this, "Error", "Failed to parse JSON file.");
    }
}

void MainWindow::saveFile()
{
    // Check if the table is empty
    if (ui->jsonTable->rowCount() == 0) {
        QMessageBox::warning(this, "Warning", "No data in the table to save.");
        return;
    }

    // Reconstruct jsonData from the table
    json jsonDataArray = json::array();
    for (int row = 0; row < ui->jsonTable->rowCount(); ++row) {
        QTableWidgetItem *emailItem = ui->jsonTable->item(row, 0);
        QTableWidgetItem *passwordItem = ui->jsonTable->item(row, 1);

        if (emailItem && passwordItem) {
            QString combined = emailItem->text() + ":" + passwordItem->text();
            jsonDataArray.push_back(combined.toStdString());
        }
    }

    // Assign jsonData for saving
    json jsonData;
    jsonData["lines"] = jsonDataArray;

    // File dialog for saving the JSON file
    QString fileName = QFileDialog::getSaveFileName(this, "Save JSON File", "", "JSON Files (*.json);;All Files (*.*)");
    if (fileName.isEmpty()) {
        return; // If the user cancels the dialog
    }

    // Ensure the file has a .json extension
    if (!fileName.endsWith(".json", Qt::CaseInsensitive)) {
        fileName += ".json";
    }

    // Convert JSON to a formatted string
    QString jsonString = QString::fromStdString(jsonData.dump(4)); // 4 spaces for indentation for readability

    // Write to file
    QFile file(fileName);
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream out(&file);
        out << jsonString;
        file.close();
        QMessageBox::information(this, "Success", "JSON data saved successfully.");
    } else {
        QMessageBox::critical(this, "Error", "Failed to save the file.");
    }
}

void MainWindow::exitApplication()
{
    QApplication::quit();
}

void MainWindow::showInstructions()
{
    // Create a dialog for displaying the instructions
    QDialog *instructionsDialog = new QDialog(this);
    instructionsDialog->setWindowTitle("Instructions");
    instructionsDialog->setModal(true);

    // Set up the layout and the label for instructions
    QVBoxLayout *layout = new QVBoxLayout(instructionsDialog);
    QLabel *instructionsLabel = new QLabel("Welcome to LeakedPasswordFinder!\n\n"
                                           "1. Enter the username in the 'Username' field.\n"
                                           "2. Specify the limit for returned entries in the 'Limit' field.\n"
                                           "3. Press the 'Submit' button or hit Enter to query the API.\n"
                                           "4. View the results in the table below.\n"
                                           "5. Use the 'Clear' button to clear the table.\n"
                                           "6. Right-click on the table to copy selected rows/columns.\n"
                                           "7. Use the 'File' menu to save or open JSON files.\n"
                                           "8. Use the 'Edit' menu to copy selected data.\n"
                                           "9. Access this 'Instructions' guide from the 'Help' menu.\n"
                                           "10. Enjoy :)\n", instructionsDialog);

    instructionsLabel->setWordWrap(true);
    layout->addWidget(instructionsLabel);

    instructionsDialog->setLayout(layout);
    instructionsDialog->resize(400,300); // Set size of instructions window
    instructionsDialog->exec(); // Display instructions dialog
}

void MainWindow::aboutApplication()
{
    QMessageBox::about(this, "About Application", "LeakedPasswordFinder by ParadoxActual\n\nThis is a Qt application that displays JSON data in a table.");
}

void MainWindow::paintEvent(QPaintEvent *event)
{
    QPainter painter(this);
    QPixmap background(":/images/background.jpg");

    painter.drawPixmap(0, 0, width(), height(), background);
}
