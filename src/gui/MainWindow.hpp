#pragma once

#include <QMainWindow>
#include <array>
#include "DepartmentState.hpp"

class QLabel;
class QTableWidget;
class QString;

class MainWindow final : public QMainWindow {
public:
    explicit MainWindow(QWidget *parent = nullptr);

private:
    void importDepartment();
    void refreshDepartment(const QString &directory);

    DepartmentState department_;
    std::array<QLabel *, 4> counters_{};
    std::array<QTableWidget *, 4> resourceTables_{};
    QLabel *departmentPath_ = nullptr;
    QLabel *summary_ = nullptr;
};
