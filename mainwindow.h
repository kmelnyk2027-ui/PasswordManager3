#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "passwordmodel.h"
#include "databasemanager.h"
#include "passwordrepository.h"
#include "passwordfilterproxymodel.h"

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onNew();
    void onEdit();
    void onDelete();
    void onSave();
    void onExit();
    void onSearchTextChanged(const QString &text);
    void onCategoryFilterChanged(const QString &category);

private:
    Ui::MainWindow *ui;
    PasswordTableModel *sourceModel;
    PasswordFilterProxyModel *proxyModel;
    PasswordRepository *repository;
    DatabaseManager dbManager;

    void loadData();
    void createSampleData();
    void updateEmptyState();
};

#endif
