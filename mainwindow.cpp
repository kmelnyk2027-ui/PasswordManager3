#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QMessageBox>
#include <QApplication>
#include <QStyle>
#include <QStatusBar>
#include <QHeaderView>
#include <QSqlError>
#include <QDebug>
#include <QDir>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    if (!dbManager.open("passwords.db")) {
        QMessageBox::critical(this, tr("Database Error"),
                              tr("Failed to open database: %1").arg(dbManager.database().lastError().text()));
        return;
    }
    if (!dbManager.initializeSchema()) {
        QMessageBox::critical(this, tr("Database Error"),
                              tr("Failed to initialize database schema."));
        return;
    }

    repository = new PasswordRepository(dbManager.database());
    sourceModel = new PasswordTableModel(this);
    sourceModel->setRepository(repository);

    proxyModel = new PasswordFilterProxyModel(this);
    proxyModel->setSourceModel(sourceModel);

    ui->tableView->setModel(proxyModel);
    ui->tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableView->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->tableView->setEditTriggers(
        QAbstractItemView::DoubleClicked |
        QAbstractItemView::EditKeyPressed |
        QAbstractItemView::SelectedClicked
        );
    ui->tableView->horizontalHeader()->setFont(QFont("Segoe UI", 10, QFont::Bold));
    ui->tableView->horizontalHeader()->setSectionResizeMode(PasswordTableModel::TitleColumn, QHeaderView::Stretch);
    ui->tableView->horizontalHeader()->setSectionResizeMode(PasswordTableModel::IdColumn, QHeaderView::ResizeToContents);
    ui->tableView->horizontalHeader()->setSectionResizeMode(PasswordTableModel::UsernameColumn, QHeaderView::ResizeToContents);
    ui->tableView->horizontalHeader()->setSectionResizeMode(PasswordTableModel::PasswordColumn, QHeaderView::ResizeToContents);
    ui->tableView->horizontalHeader()->setSectionResizeMode(PasswordTableModel::WebsiteColumn, QHeaderView::ResizeToContents);
    ui->tableView->horizontalHeader()->setSectionResizeMode(PasswordTableModel::CategoryColumn, QHeaderView::ResizeToContents);
    ui->tableView->horizontalHeader()->setSectionResizeMode(PasswordTableModel::UpdatedAtColumn, QHeaderView::ResizeToContents);

    loadData();

    if (sourceModel->rowCount() == 0) {
        createSampleData();
        loadData();
    }

    ui->actionNew->setIcon(QApplication::style()->standardIcon(QStyle::SP_FileIcon));
    ui->actionEdit->setIcon(QApplication::style()->standardIcon(QStyle::SP_FileDialogDetailedView));
    ui->actionDelete->setIcon(QApplication::style()->standardIcon(QStyle::SP_TrashIcon));
    ui->actionSave->setIcon(QApplication::style()->standardIcon(QStyle::SP_DialogSaveButton));
    ui->actionExit->setIcon(QApplication::style()->standardIcon(QStyle::SP_DialogCloseButton));

    connect(ui->actionNew, &QAction::triggered, this, &MainWindow::onNew);
    connect(ui->actionEdit, &QAction::triggered, this, &MainWindow::onEdit);
    connect(ui->actionDelete, &QAction::triggered, this, &MainWindow::onDelete);
    connect(ui->actionSave, &QAction::triggered, this, &MainWindow::onSave);
    connect(ui->actionExit, &QAction::triggered, this, &MainWindow::onExit);
    connect(ui->searchEdit, &QLineEdit::textChanged, this, &MainWindow::onSearchTextChanged);
    connect(ui->categoryCombo, &QComboBox::currentTextChanged, this, &MainWindow::onCategoryFilterChanged);

    updateEmptyState();
    statusBar()->showMessage(tr("Ready"), 2000);
}

MainWindow::~MainWindow()
{
    delete ui;
    delete repository;
}

void MainWindow::loadData()
{
    QList<PasswordEntry> entries = repository->loadAll();
    sourceModel->setEntries(entries);
    updateEmptyState();
    statusBar()->showMessage(tr("Loaded %1 records").arg(entries.size()), 2000);
}

void MainWindow::createSampleData()
{
    PasswordEntry e;

    e.title = "GitHub";
    e.username = "user@example.com";
    e.password = "gh_secret_123";
    e.website = "https://github.com";
    e.category = "Development";
    e.updatedAt = QDateTime::currentDateTime();
    repository->insert(e);

    e.title = "Google";
    e.username = "myaccount@gmail.com";
    e.password = "google_pass";
    e.website = "https://google.com";
    e.category = "Email";
    e.updatedAt = QDateTime::currentDateTime();
    repository->insert(e);

    e.title = "Facebook";
    e.username = "user@facebook.com";
    e.password = "fb_password";
    e.website = "https://facebook.com";
    e.category = "Social";
    e.updatedAt = QDateTime::currentDateTime();
    repository->insert(e);

    e.title = "AWS Console";
    e.username = "admin@company.com";
    e.password = "aws_secret";
    e.website = "https://aws.amazon.com";
    e.category = "Development";
    e.updatedAt = QDateTime::currentDateTime();
    repository->insert(e);

    e.title = "Outlook";
    e.username = "work@company.com";
    e.password = "outlook_pass";
    e.website = "https://outlook.com";
    e.category = "Email";
    e.updatedAt = QDateTime::currentDateTime();
    repository->insert(e);
}

void MainWindow::updateEmptyState()
{
    bool empty = (proxyModel->rowCount() == 0);
    ui->emptyLabel->setVisible(empty);
    ui->tableView->setVisible(!empty);
}

void MainWindow::onSearchTextChanged(const QString &text)
{
    proxyModel->setSearchText(text);
    updateEmptyState();
}

void MainWindow::onCategoryFilterChanged(const QString &category)
{
    proxyModel->setCategoryFilter(category);
    updateEmptyState();
}

void MainWindow::onNew()
{
    PasswordEntry empty;
    empty.title = "";
    empty.username = "";
    empty.password = "";
    empty.website = "";
    empty.category = "";
    empty.updatedAt = QDateTime::currentDateTime();
    if (!repository->insert(empty)) {
        QMessageBox::warning(this, tr("Error"), tr("Could not create new record."));
        return;
    }
    loadData();
    int newRow = sourceModel->rowCount() - 1;
    QModelIndex sourceIdx = sourceModel->index(newRow, PasswordTableModel::TitleColumn);
    QModelIndex proxyIdx = proxyModel->mapFromSource(sourceIdx);
    ui->tableView->scrollTo(proxyIdx);
    ui->tableView->setCurrentIndex(proxyIdx);
    ui->tableView->edit(proxyIdx);
    statusBar()->showMessage(tr("New record added"), 2000);
}

void MainWindow::onEdit()
{
    QModelIndex current = ui->tableView->currentIndex();
    if (!current.isValid()) return;
    ui->tableView->edit(current);
    statusBar()->showMessage(tr("Editing..."), 2000);
}

void MainWindow::onDelete()
{
    QModelIndex current = ui->tableView->currentIndex();
    if (!current.isValid()) return;
    QModelIndex sourceIdx = proxyModel->mapToSource(current);
    int row = sourceIdx.row();
    PasswordEntry e = sourceModel->entryAt(row);
    QMessageBox::StandardButton reply = QMessageBox::question(
        this, tr("Delete Record"),
        tr("Are you sure you want to delete the selected record?"),
        QMessageBox::Yes | QMessageBox::No);
    if (reply == QMessageBox::Yes) {
        if (!repository->remove(e.id)) {
            QMessageBox::warning(this, tr("Error"), tr("Could not delete record."));
            return;
        }
        loadData();
        statusBar()->showMessage(tr("Record deleted"), 2000);
    }
}

void MainWindow::onSave()
{
    statusBar()->showMessage(tr("All changes already saved automatically."), 2000);
}

void MainWindow::onExit()
{
    close();
}
