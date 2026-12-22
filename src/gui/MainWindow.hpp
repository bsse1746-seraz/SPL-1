#pragma once

#include <QMainWindow>
#include <array>
#include "DepartmentState.hpp"

class QLabel;
class QTableWidget;
class QString;
class QPushButton;
class QComboBox;
class QSpinBox;
class QProgressBar;
class QThread;
class QCloseEvent;
class QStackedWidget;

class MainWindow final : public QMainWindow {
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    void importDepartment();
    void refreshDepartment(const QString &directory);
    void startGeneration();
    void setGenerating(bool busy);
    void refreshSchedule();
    void refreshTimetableResources();
    void refreshMakeup();
    void clearMakeupOptions();
    void suggestMakeup();
    void confirmMakeup();

    DepartmentState department_;
    std::array<QLabel *, 4> counters_{};
    std::array<QTableWidget *, 4> resourceTables_{};
    QLabel *departmentPath_ = nullptr;
    QLabel *summary_ = nullptr;
    QPushButton *importButton_ = nullptr;
    QPushButton *generateButton_ = nullptr;
    QComboBox *searchMode_ = nullptr;
    QComboBox *generationMode_ = nullptr;
    QSpinBox *attemptLimit_ = nullptr;
    QLabel *generationStatus_ = nullptr;
    QProgressBar *progress_ = nullptr;
    QLabel *scheduleStatus_ = nullptr;
    QTableWidget *scheduleTable_ = nullptr;
    QTableWidget *weeklyGrid_ = nullptr;
    QComboBox *timetableScope_ = nullptr;
    QComboBox *timetableResource_ = nullptr;
    QStackedWidget *timetableViews_ = nullptr;
    QLabel *weeklyLegend_ = nullptr;
    QComboBox *makeupSession_ = nullptr;
    QPushButton *suggestMakeupButton_ = nullptr;
    QPushButton *confirmMakeupButton_ = nullptr;
    QLabel *makeupStatus_ = nullptr;
    QTableWidget *makeupTable_ = nullptr;
    std::vector<timetablex::MakeupOption> makeupOptions_;
    QThread *worker_ = nullptr;
};
