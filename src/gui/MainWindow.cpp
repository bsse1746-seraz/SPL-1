#include "MainWindow.hpp"

#include <QWidget>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QGridLayout>
#include <QListWidget>
#include <QStackedWidget>
#include <QLabel>
#include <QStatusBar>
#include <QStringList>
#include <QFrame>
#include <QPushButton>
#include <QFileDialog>
#include <QMessageBox>
#include <QTableWidget>
#include <QHeaderView>
#include <QDir>
#include <QAbstractItemView>
#include <QComboBox>
#include <QSpinBox>
#include <QProgressBar>
#include <QThread>
#include <QCloseEvent>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QColor>
#include <QBrush>
#include <QVariant>

#include "timetablex/core/SchedulingRules.hpp"

#include <algorithm>
#include <memory>
#include <numeric>

#include <exception>
#include <filesystem>
#include <vector>

namespace {

// The complete department can have simultaneous classes. Only a single
// resource's conflict-free timetable is rendered as a one-column-per-day grid.
enum TimetableScope { AllSessions, ByBatch, ByTeacher, ByRoom };

QString display(const std::string &value) {
    return QString::fromUtf8(value.data(), static_cast<qsizetype>(value.size()));
}

QString count(std::size_t value) {
    return QString::number(static_cast<qulonglong>(value));
}

QString designation(timetablex::TeacherDesignation value) {
    using D = timetablex::TeacherDesignation;
    switch (value) {
    case D::Professor: return "Professor";
    case D::AssociateProfessor: return "Associate Professor";
    case D::AssistantProfessor: return "Assistant Professor";
    case D::Lecturer: return "Lecturer";
    }
    return "Unknown";
}

QString dayName(int day) {
    static const QStringList days{"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday"};
    return days.at(day);
}

QString timeAt(int unit) {
    const int minutes = 9 * 60 + unit * 30;
    return QString("%1:%2").arg(minutes / 60, 2, 10, QChar('0'))
                           .arg(minutes % 60, 2, 10, QChar('0'));
}

QString dayList(const std::vector<int> &days, const QString &empty) {
    QStringList result;
    for (int day : days)
        result << dayName(day);
    return result.isEmpty() ? empty : result.join(", ");
}

QString preferredTimes(const std::vector<timetablex::PreferredTimeRange> &ranges) {
    QStringList result;
    for (const auto &range : ranges)
        result << (timeAt(range.startUnit) + "-" + timeAt(range.endUnit));
    return result.isEmpty() ? QString("Any time") : result.join(", ");
}

QString unavailableTimes(const std::vector<bool> &available) {
    QStringList result;
    for (int day = 0; day < 5; ++day) {
        int unit = 0;
        while (unit < 16) {
            if (available.at(day * 16 + unit)) {
                ++unit;
                continue;
            }
            const int start = unit;
            while (unit < 16 && !available.at(day * 16 + unit))
                ++unit;
            result << (dayName(day) + " " + timeAt(start) + "-" + timeAt(unit));
        }
    }
    return result.isEmpty() ? QString("None") : result.join("; ");
}

QString pattern(const std::vector<int> &values) {
    QStringList result;
    for (int minutes : values)
        result << QString::number(minutes);
    return result.isEmpty() ? QString("-") : result.join(" + ");
}

QTableWidget *makeTable(const QStringList &headers) {
    auto *table = new QTableWidget(0, static_cast<int>(headers.size()));
    table->setHorizontalHeaderLabels(headers);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setAlternatingRowColors(true);
    table->setWordWrap(false);
    table->verticalHeader()->hide();
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    table->horizontalHeader()->setStretchLastSection(false);
    return table;
}

void addRow(QTableWidget *table, const QStringList &values) {
    const int row = table->rowCount();
    table->insertRow(row);
    for (qsizetype column = 0; column < values.size(); ++column)
        {
        auto *item = new QTableWidgetItem(values.at(column));
        item->setToolTip(values.at(column));
        table->setItem(row, static_cast<int>(column), item);
    }
}

struct GenerationJob {
    timetablex::ScheduleResult result;
    QString error;
};

} // namespace

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    setWindowTitle("TimeTableX | Academic Scheduling System");
    resize(1100, 700);
    setMinimumSize(720, 480);

    auto *root = new QWidget(this);
    setCentralWidget(root);
    auto *layout = new QHBoxLayout(root);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    auto *sidebar = new QWidget;
    sidebar->setObjectName("sidebar");
    sidebar->setFixedWidth(210);
    auto *side = new QVBoxLayout(sidebar);
    auto *brand = new QLabel("TimeTableX");
    brand->setObjectName("brand");
    side->addWidget(brand);
    auto *nav = new QListWidget;
    const QStringList names{"Dashboard", "Teachers", "Courses", "Batches", "Rooms",
                            "Generate", "Timetable", "Make-up", "Export"};
    nav->addItems(names);
    side->addWidget(nav, 1);
    side->addWidget(new QLabel("IIT | University of Dhaka"));
    layout->addWidget(sidebar);

    auto *pages = new QStackedWidget;
    layout->addWidget(pages, 1);

    const std::array<QStringList, 4> headers{{
        {"ID", "Teacher", "Designation", "Preferred days", "Preferred times",
         "Requested days off", "Unavailable"},
        {"Course", "Teacher", "Batch", "Theory credits", "Lab credits",
         "Theory pattern (min)", "Lab pattern (min)"},
        {"ID", "Batch", "Students"},
        {"ID", "Room", "Type", "Capacity"}
    }};

    for (int i = 0; i < names.size(); ++i) {
        auto *page = new QWidget; page->setObjectName("contentPage");
        auto *body = new QVBoxLayout(page);
        body->setContentsMargins(28, 24, 28, 24);
        auto *heading = new QLabel(names.at(i));
        heading->setObjectName("heading");
        body->addWidget(heading);

        if (i == 0) {
            body->addWidget(new QLabel("Manage your academic timetable"));
            auto *grid = new QGridLayout;
            const QStringList metrics{"Teachers", "Courses", "Batches", "Rooms"};
            for (int j = 0; j < metrics.size(); ++j) {
                auto *card = new QFrame;
                card->setObjectName("card");
                auto *content = new QVBoxLayout(card);
                content->addWidget(new QLabel(metrics.at(j)));
                auto *value = new QLabel("0");
                value->setObjectName("heading");
                counters_[j] = value;
                content->addWidget(value);
                grid->addWidget(card, j / 2, j % 2);
            }
            body->addLayout(grid);

            importButton_ = new QPushButton("Import department folder");
            importButton_->setObjectName("importButton");
            body->addWidget(importButton_);
            connect(importButton_, &QPushButton::clicked, this, &MainWindow::importDepartment);
            auto *instructions = new QLabel("Choose a folder containing teachers.csv, rooms.csv, groups.csv and courses.csv.");
            instructions->setWordWrap(true);
            body->addWidget(instructions);

            departmentPath_ = new QLabel("No department data loaded.");
            departmentPath_->setTextFormat(Qt::PlainText);
            departmentPath_->setWordWrap(true);
            departmentPath_->setTextInteractionFlags(Qt::TextSelectableByMouse);
            body->addWidget(departmentPath_);
            summary_ = new QLabel("Required sessions: 0 | Students: 0");
            summary_->setWordWrap(true);
            body->addWidget(summary_);
            body->addStretch();
        } else if (i >= 1 && i <= 4) {
            auto *description = new QLabel("Read-only department data. Import or replace the dataset from Dashboard.");
            description->setWordWrap(true);
            body->addWidget(description);
            resourceTables_[i - 1] = makeTable(headers[i - 1]);
            body->addWidget(resourceTables_[i - 1], 1);
        } else if (i == 5) {
            auto *intro = new QLabel("Generate a valid timetable from the loaded department.");
            intro->setWordWrap(true);
            body->addWidget(intro);

            body->addWidget(new QLabel("Search strategy"));
            searchMode_ = new QComboBox;
            searchMode_->addItems({"MRV + forward checking", "Input-order backtracking"});
            body->addWidget(searchMode_);

            body->addWidget(new QLabel("Scheduling objective"));
            generationMode_ = new QComboBox;
            generationMode_->addItems({"Optimize teacher preferences", "First valid timetable"});
            body->addWidget(generationMode_);

            body->addWidget(new QLabel("Additional optimization attempts"));
            attemptLimit_ = new QSpinBox;
            attemptLimit_->setRange(0, 1000000);
            attemptLimit_->setValue(static_cast<int>(timetablex::DEFAULT_IMPROVEMENT_ATTEMPTS));
            body->addWidget(attemptLimit_);
            auto *hint = new QLabel("The attempt limit applies to preference improvement, not the initial feasibility search.");
            hint->setWordWrap(true);
            body->addWidget(hint);
            connect(generationMode_, &QComboBox::currentIndexChanged, this, [this](int index) {
                attemptLimit_->setEnabled(worker_ == nullptr && index == 0);
            });

            generateButton_ = new QPushButton("Generate timetable");
            generateButton_->setObjectName("importButton");
            generateButton_->setEnabled(false);
            body->addWidget(generateButton_);
            connect(generateButton_, &QPushButton::clicked, this, &MainWindow::startGeneration);

            progress_ = new QProgressBar;
            progress_->setRange(0, 0);
            progress_->setTextVisible(false);
            progress_->hide();
            body->addWidget(progress_);

            generationStatus_ = new QLabel("Import a department from Dashboard first.");
            generationStatus_->setTextFormat(Qt::PlainText);
            generationStatus_->setWordWrap(true);
            body->addWidget(generationStatus_);
            body->addStretch();
        } else if (i == 6) {
            scheduleStatus_ = new QLabel("No timetable generated. Use the Generate page.");
            scheduleStatus_->setWordWrap(true);
            body->addWidget(scheduleStatus_);
            auto *filters = new QHBoxLayout;
            filters->addWidget(new QLabel("View"));
            timetableScope_ = new QComboBox;
            timetableScope_->addItems({"All sessions (list)", "Batch (weekly)",
                                       "Teacher (weekly)", "Room (weekly)"});
            timetableScope_->setCurrentIndex(ByBatch);
            filters->addWidget(timetableScope_);
            timetableResource_ = new QComboBox;
            filters->addWidget(timetableResource_, 1);
            body->addLayout(filters);

            weeklyLegend_ = new QLabel("Theory (blue)  |  Laboratory (green)  |  Lunch break (grey)");
            weeklyLegend_->setWordWrap(true);
            body->addWidget(weeklyLegend_);
            timetableViews_ = new QStackedWidget;
            scheduleTable_ = makeTable({"Day", "Start", "End", "Course", "Type", "Teacher", "Batch", "Room"});
            timetableViews_->addWidget(scheduleTable_);

            weeklyGrid_ = new QTableWidget(timetablex::UNITS_PER_DAY, timetablex::DAYS_PER_WEEK);
            QStringList days, times;
            for (int day = 0; day < timetablex::DAYS_PER_WEEK; ++day)
                days << QString::fromLatin1(timetablex::DAY_NAMES[day]);
            for (int unit = 0; unit < timetablex::UNITS_PER_DAY; ++unit)
                times << (timeAt(unit) + " - " + timeAt(unit + 1));
            weeklyGrid_->setHorizontalHeaderLabels(days);
            weeklyGrid_->setVerticalHeaderLabels(times);
            weeklyGrid_->setEditTriggers(QAbstractItemView::NoEditTriggers);
            weeklyGrid_->setSelectionMode(QAbstractItemView::NoSelection);
            weeklyGrid_->setFocusPolicy(Qt::NoFocus);
            weeklyGrid_->setWordWrap(true);
            weeklyGrid_->horizontalHeader()->setMinimumSectionSize(125);
            weeklyGrid_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
            weeklyGrid_->verticalHeader()->setSectionResizeMode(QHeaderView::Fixed);
            weeklyGrid_->verticalHeader()->setDefaultSectionSize(32);
            weeklyGrid_->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
            weeklyGrid_->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
            timetableViews_->addWidget(weeklyGrid_);
            body->addWidget(timetableViews_, 1);
            connect(timetableScope_, &QComboBox::currentIndexChanged, this, [this](int) {
                refreshTimetableResources();
                refreshSchedule();
            });
            connect(timetableResource_, &QComboBox::currentIndexChanged, this, [this](int) {
                refreshSchedule();
            });
            refreshTimetableResources();
            refreshSchedule();
        } else if (i == 7) {
            auto *intro = new QLabel("Replace one cancelled occurrence with a later feasible slot in this week. All other classes remain fixed.");
            intro->setWordWrap(true);
            body->addWidget(intro);
            body->addWidget(new QLabel("Cancelled class"));
            makeupSession_ = new QComboBox;
            makeupSession_->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
            makeupSession_->setMinimumContentsLength(16);
            body->addWidget(makeupSession_);
            suggestMakeupButton_ = new QPushButton("Find make-up options");
            suggestMakeupButton_->setObjectName("importButton");
            body->addWidget(suggestMakeupButton_);
            makeupStatus_ = new QLabel;
            makeupStatus_->setWordWrap(true);
            makeupStatus_->setTextFormat(Qt::PlainText);
            body->addWidget(makeupStatus_);
            makeupTable_ = makeTable({"Day", "Start", "End", "Room", "Preference penalty"});
            makeupTable_->setSelectionMode(QAbstractItemView::SingleSelection);
            body->addWidget(makeupTable_, 1);
            confirmMakeupButton_ = new QPushButton("Confirm selected replacement");
            confirmMakeupButton_->setObjectName("importButton");
            body->addWidget(confirmMakeupButton_);
            connect(makeupSession_, &QComboBox::currentIndexChanged, this, [this](int) {
                clearMakeupOptions();
                makeupStatus_->setText("Find options for the selected class. No timetable changes have been made.");
            });
            connect(suggestMakeupButton_, &QPushButton::clicked, this, &MainWindow::suggestMakeup);
            connect(makeupTable_, &QTableWidget::itemSelectionChanged, this, [this] {
                const int row = makeupTable_->currentRow();
                confirmMakeupButton_->setEnabled(row >= 0 &&
                    static_cast<std::size_t>(row) < makeupOptions_.size() &&
                    !makeupTable_->selectedItems().isEmpty());
            });
            connect(confirmMakeupButton_, &QPushButton::clicked, this, &MainWindow::confirmMakeup);
            refreshMakeup();
        } else {
            auto *message = new QLabel("This page is reserved for a subsequent implementation milestone.");
            message->setWordWrap(true);
            body->addWidget(message);
            body->addStretch();
        }

        if (i == 5) {
            auto *scroll = new QScrollArea;
            scroll->setWidgetResizable(true);
            scroll->setFrameShape(QFrame::NoFrame);
            scroll->setWidget(page);
            pages->addWidget(scroll);
        } else {
            pages->addWidget(page);
        }
    }

    connect(nav, &QListWidget::currentRowChanged, pages, &QStackedWidget::setCurrentIndex);
    nav->setCurrentRow(0);
    statusBar()->showMessage("No department loaded");

    setStyleSheet(R"(
        QMainWindow, QStackedWidget, QScrollArea, #contentPage { background: #f1f5f9; }
        QLabel { color: #142238; font-size: 14px; }
        #sidebar { background: #18263b; }
        #sidebar QLabel { color: #e2e8f0; }
        #brand { font-size: 24px; font-weight: bold; padding: 12px; }
        QListWidget { background: #18263b; color: white; border: none; outline: none; font-size: 15px; }
        QListWidget::item { padding: 12px; border-radius: 5px; }
        QListWidget::item:selected { background: #2563eb; }
        QListWidget::item:hover:!selected { background: #334155; }
        #heading { font-size: 28px; font-weight: bold; }
        #card { background: white; border: 1px solid #dbe3ed; border-radius: 8px; }
        #importButton { background: #2563eb; color: white; border: none; border-radius: 5px; padding: 10px; font-weight: bold; }
        #importButton:hover { background: #1d4ed8; }
        #importButton:disabled { background: #94a3b8; }
        QComboBox, QSpinBox { background: white; color: #142238; border: 1px solid #cbd5e1; border-radius: 4px; padding: 5px; }
        QComboBox QAbstractItemView { background: white; color: #142238; selection-background-color: #2563eb; selection-color: white; }
        #importButton:focus { border: 2px solid #142238; }
        QTableWidget { background: white; alternate-background-color: #f8fafc; color: #142238; gridline-color: #dbe3ed; border: 1px solid #dbe3ed; selection-background-color: #2563eb; selection-color: white; }
        QHeaderView::section { background: #e2e8f0; color: #142238; padding: 6px; border: 1px solid #dbe3ed; font-weight: bold; }
        QStatusBar { background: #e2e8f0; color: #142238; }
    )");
}

void MainWindow::importDepartment() {
    if (worker_)
        return;
    const QString directory = QFileDialog::getExistingDirectory(
        this, "Select department folder", QDir::currentPath());
    if (directory.isEmpty())
        return;

    try {
        department_.importDirectory(std::filesystem::u8path(directory.toUtf8().toStdString()));
    } catch (const std::exception &error) {
        QMessageBox message(QMessageBox::Warning, "Department import failed",
                            QString::fromUtf8(error.what()), QMessageBox::Ok, this);
        message.setTextFormat(Qt::PlainText);
        message.setInformativeText(department_.dataset()
            ? "The previously loaded department has been retained."
            : "No department has been loaded.");
        message.exec();
        return;
    }

    refreshDepartment(directory);
    refreshTimetableResources();
    generationStatus_->setText("Department ready. Select a search strategy and generate.");
    refreshSchedule();
    refreshMakeup();
    setGenerating(false);
}

void MainWindow::refreshDepartment(const QString &directory) {
    const auto &data = *department_.dataset();
    const auto &problem = data.problem;

    counters_[0]->setText(count(problem.teacherNames.size()));
    counters_[1]->setText(count(problem.courses.size()));
    counters_[2]->setText(count(problem.groups.size()));
    counters_[3]->setText(count(problem.rooms.size()));

    long long students = 0;
    for (const auto &group : problem.groups)
        students += group.size;

    departmentPath_->setText("Loaded folder: " + QDir::toNativeSeparators(directory));
    summary_->setText("Required sessions: " + count(problem.sessions.size())
                      + " | Students: " + QString::number(students));

    for (auto *table : resourceTables_)
        table->setRowCount(0);

    for (std::size_t i = 0; i < problem.teacherNames.size(); ++i) {
        const auto &pref = problem.preferences.at(i);
        addRow(resourceTables_[0], {
            display(data.teacherIds.at(i)), display(problem.teacherNames.at(i)),
            designation(pref.designation), dayList(pref.preferredDays, "Any day"),
            preferredTimes(pref.preferredTimeRanges), dayList(pref.requestedDaysOff, "None"),
            unavailableTimes(problem.available.at(i))
        });
    }

    for (const auto &course : problem.courses) {
        addRow(resourceTables_[1], {
            display(course.course), display(problem.teacherNames.at(course.teacher)),
            display(problem.groups.at(course.batch).name),
            display(timetablex::formatCredits(course.theoryQuarterCredits)),
            display(timetablex::formatCredits(course.labQuarterCredits)),
            pattern(course.theoryPatternMinutes), pattern(course.labPatternMinutes)
        });
    }

    for (std::size_t i = 0; i < problem.groups.size(); ++i) {
        const auto &group = problem.groups.at(i);
        addRow(resourceTables_[2], {display(data.batchIds.at(i)), display(group.name),
                                    QString::number(group.size)});
    }

    for (std::size_t i = 0; i < problem.rooms.size(); ++i) {
        const auto &room = problem.rooms.at(i);
        addRow(resourceTables_[3], {display(data.roomIds.at(i)), display(room.name),
                                    room.type == timetablex::RoomType::ComputerLab ? "Computer lab" : "Classroom",
                                    QString::number(room.capacity)});
    }

    for (auto *table : resourceTables_) {
        table->resizeColumnsToContents();
        for (int column = 0; column < table->columnCount(); ++column)
            table->setColumnWidth(column, table->columnWidth(column) + 24);
    }

    statusBar()->showMessage("Department loaded and validated");
}


MainWindow::~MainWindow() {
    // The worker only owns a copied Problem, never GUI objects.
    if (worker_)
        worker_->wait();
}

void MainWindow::closeEvent(QCloseEvent *event) {
    if (worker_) {
        statusBar()->showMessage("Scheduling is in progress. Wait for it to finish before closing.");
        event->ignore();
        return;
    }
    QMainWindow::closeEvent(event);
}

void MainWindow::setGenerating(bool busy) {
    importButton_->setEnabled(!busy);
    generateButton_->setEnabled(!busy && department_.dataset() != nullptr);
    searchMode_->setEnabled(!busy);
    generationMode_->setEnabled(!busy);
    attemptLimit_->setEnabled(!busy && generationMode_->currentIndex() == 0);
    progress_->setVisible(busy);
}

void MainWindow::startGeneration() {
    if (worker_ || !department_.dataset())
        return;

    // Copy input before launching the worker; GUI import stays disabled until completion.
    const auto problem = department_.dataset()->problem;
    const auto mode = searchMode_->currentIndex() == 0
        ? timetablex::SearchMode::MRVForwardChecking : timetablex::SearchMode::InputOrder;
    const bool optimize = generationMode_->currentIndex() == 0;
    const long long limit = attemptLimit_->value();
    auto job = std::make_shared<GenerationJob>();

    department_.clearSchedule();
    refreshSchedule();
    refreshMakeup();
    generationStatus_->setText("Generating timetable. Please wait...");
    statusBar()->showMessage("Scheduling in progress");
    worker_ = QThread::create([problem, mode, optimize, limit, job] {
        try {
            const timetablex::SchedulingService service;
            job->result = optimize ? service.optimize(problem, limit, mode)
                                   : service.generate(problem, mode);
        } catch (const std::exception &error) {
            job->error = QString::fromUtf8(error.what());
        } catch (...) {
            job->error = "Unknown scheduling error";
        }
    });
    worker_->setParent(this);
    connect(worker_, &QThread::finished, this, [this, job] {
        auto *finishedWorker = worker_;
        worker_ = nullptr;
        finishedWorker->deleteLater();
        setGenerating(false);

        if (!job->error.isEmpty()) {
            generationStatus_->setText("Scheduling failed: " + job->error);
            statusBar()->showMessage("Scheduling failed");
            return;
        }
        if (!job->result.found) {
            generationStatus_->setText("No feasible timetable. The search exhausted the available assignments. "
                "Check room capacities, laboratory rooms and teacher availability.");
            statusBar()->showMessage("No feasible timetable");
            return;
        }

        try {
            department_.publishSchedule(std::move(job->result));
        } catch (const std::exception &error) {
            generationStatus_->setText("Cannot publish timetable: " + QString::fromUtf8(error.what()));
            statusBar()->showMessage("Timetable validation failed");
            return;
        }

        const auto &result = *department_.schedule();
        const auto &penalty = result.preferencePenalty;
        QString certification;
        switch (result.optimization.status) {
        case timetablex::OptimizationStatus::Optimal:
            certification = "Preference optimum proven"; break;
        case timetablex::OptimizationStatus::AttemptLimit:
            certification = "Improvement limit reached; best valid timetable retained"; break;
        default:
            certification = "First valid timetable"; break;
        }
        const QString strategy = result.search.mode == timetablex::SearchMode::MRVForwardChecking
            ? "MRV + forward checking" : "Input-order backtracking";
        generationStatus_->setText(
            "Success: " + count(result.placements.size()) + " sessions assigned; 0 hard-constraint violations.\n"
            + certification + "\nSearch: " + strategy
            + "\nFeasibility attempts: " + QString::number(result.attempts)
            + " | Backtracks: " + QString::number(result.backtracks)
            + "\nImprovement attempts: " + QString::number(result.optimization.attempts)
            + "\nPreference penalty: " + QString::number(penalty.total())
            + "\nBy designation (Professor, Associate, Assistant, Lecturer): "
            + QString::number(penalty.byDesignation[0]) + ", " + QString::number(penalty.byDesignation[1])
            + ", " + QString::number(penalty.byDesignation[2]) + ", " + QString::number(penalty.byDesignation[3])
            + "\nOpen Timetable to inspect the assigned classes.");
        refreshSchedule();
        refreshMakeup();
        statusBar()->showMessage("Timetable generated and validated");
    });
    setGenerating(true);
    worker_->start();
}

void MainWindow::refreshTimetableResources() {
    const QSignalBlocker blocker(timetableResource_);
    timetableResource_->clear();
    const int scope = timetableScope_->currentIndex();
    const auto *data = department_.dataset();
    timetableResource_->setVisible(scope != AllSessions);
    timetableResource_->setEnabled(scope != AllSessions && data != nullptr);
    if (!data || scope == AllSessions)
        return;

    const auto &problem = data->problem;
    if (scope == ByBatch) {
        for (std::size_t i = 0; i < problem.groups.size(); ++i)
            timetableResource_->addItem(display(data->batchIds.at(i)) + " - " + display(problem.groups[i].name));
    } else if (scope == ByTeacher) {
        for (std::size_t i = 0; i < problem.teacherNames.size(); ++i)
            timetableResource_->addItem(display(data->teacherIds.at(i)) + " - " + display(problem.teacherNames[i]));
    } else if (scope == ByRoom) {
        for (std::size_t i = 0; i < problem.rooms.size(); ++i)
            timetableResource_->addItem(display(data->roomIds.at(i)) + " - " + display(problem.rooms[i].name));
    }
}

void MainWindow::refreshSchedule() {
    scheduleTable_->setRowCount(0);
    weeklyGrid_->clearSpans();
    weeklyGrid_->clearContents();
    const int scope = timetableScope_->currentIndex();
    const int resource = timetableResource_->currentIndex();
    const bool weekly = scope != AllSessions;
    timetableViews_->setCurrentIndex(weekly ? 1 : 0);
    weeklyLegend_->setVisible(weekly);
    const auto *result = department_.schedule();
    if (!result) {
        scheduleStatus_->setText("No timetable generated. Use the Generate page.");
        return;
    }
    if (weekly && resource < 0) {
        scheduleStatus_->setText("Choose a resource to view its timetable.");
        return;
    }
    const auto &problem = department_.dataset()->problem;
    if (weekly) {
        for (int day = 0; day < timetablex::DAYS_PER_WEEK; ++day) {
            const int lunch = timetablex::THEORY_END_UNIT;
            const int duration = timetablex::LAB_START_UNIT - lunch;
            auto *item = new QTableWidgetItem("Lunch break");
            item->setBackground(QBrush(QColor("#e2e8f0")));
            item->setForeground(QBrush(QColor("#475569")));
            item->setTextAlignment(Qt::AlignCenter);
            weeklyGrid_->setItem(lunch, day, item);
            weeklyGrid_->setSpan(lunch, day, duration, 1);
        }
    }
    std::vector<std::size_t> order(result->placements.size());
    std::iota(order.begin(), order.end(), std::size_t{0});
    std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
        return result->placements[a].slot < result->placements[b].slot;
    });
    std::size_t shown = 0;
    for (std::size_t i : order) {
        const auto &session = problem.sessions[i];
        const auto &placement = result->placements[i];
        if ((scope == ByBatch && session.batch != resource) ||
            (scope == ByTeacher && session.teacher != resource) ||
            (scope == ByRoom && placement.room != resource))
            continue;
        ++shown;
        const int day = placement.slot / timetablex::UNITS_PER_DAY;
        const int start = placement.slot % timetablex::UNITS_PER_DAY;
        const QString course = display(session.course);
        const QString type = session.isLab ? "Lab" : "Theory";
        const QString teacher = display(problem.teacherNames.at(session.teacher));
        const QString batch = display(problem.groups.at(session.batch).name);
        const QString room = display(problem.rooms.at(placement.room).name);
        const QString begin = timeAt(start);
        const QString end = timeAt(start + session.durationUnits);
        if (!weekly) {
            addRow(scheduleTable_, {dayName(day), begin, end, course, type, teacher, batch, room});
            continue;
        }
        const QString firstDetail = scope == ByBatch ? teacher : batch;
        const QString secondDetail = scope == ByRoom ? teacher : room;
        auto *item = new QTableWidgetItem(course + " (" + type + ")\n" + firstDetail + "\n" + secondDetail);
        item->setToolTip(course + " (" + type + ")\n" + dayName(day) + " " + begin + " - " + end +
                         "\nTeacher: " + teacher + "\nBatch: " + batch + "\nRoom: " + room);
        item->setBackground(QBrush(QColor(session.isLab ? "#dcfce7" : "#dbeafe")));
        item->setForeground(QBrush(QColor(session.isLab ? "#14532d" : "#1e3a8a")));
        item->setTextAlignment(Qt::AlignCenter);
        weeklyGrid_->setItem(start, day, item);
        if (session.durationUnits > 1)
            weeklyGrid_->setSpan(start, day, session.durationUnits, 1);
    }
    if (!weekly) {
        scheduleTable_->resizeColumnsToContents();
        for (int column = 0; column < scheduleTable_->columnCount(); ++column)
            scheduleTable_->setColumnWidth(column, scheduleTable_->columnWidth(column) + 24);
    }
    scheduleStatus_->setText(count(shown) + " of " + count(result->placements.size()) +
        " validated sessions" + (weekly ? QString(" | ") + timetableResource_->currentText() : QString()));
}


void MainWindow::clearMakeupOptions() {
    makeupOptions_.clear();
    const QSignalBlocker blocker(makeupTable_);
    makeupTable_->clearSelection();
    makeupTable_->setRowCount(0);
    confirmMakeupButton_->setEnabled(false);
}

void MainWindow::refreshMakeup() {
    clearMakeupOptions();
    const QSignalBlocker blocker(makeupSession_);
    makeupSession_->clear();
    const auto *result = department_.schedule();
    const bool ready = result && !result->placements.empty();
    makeupSession_->setEnabled(ready);
    suggestMakeupButton_->setEnabled(ready);
    if (!ready) {
        makeupStatus_->setText("Generate a valid timetable before scheduling a make-up class.");
        return;
    }
    const auto &problem = department_.dataset()->problem;
    std::vector<std::size_t> order(result->placements.size());
    std::iota(order.begin(), order.end(), std::size_t{0});
    std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
        return result->placements[a].slot < result->placements[b].slot;
    });
    for (std::size_t i : order) {
        const auto &session = problem.sessions[i];
        const auto &placement = result->placements[i];
        const int start = placement.slot % timetablex::UNITS_PER_DAY;
        const QString label = dayName(placement.slot / timetablex::UNITS_PER_DAY) + " " +
            timeAt(start) + "-" + timeAt(start + session.durationUnits) + " | " +
            display(session.course) + " | " + display(problem.groups.at(session.batch).name) +
            " | " + display(problem.teacherNames.at(session.teacher)) + " | " +
            display(problem.rooms.at(placement.room).name);
        makeupSession_->addItem(label, QVariant::fromValue(static_cast<qulonglong>(i)));
        makeupSession_->setItemData(makeupSession_->count() - 1, label, Qt::ToolTipRole);
    }
    makeupStatus_->setText("Select a cancelled class to find alternatives. No timetable changes have been made.");
}

void MainWindow::suggestMakeup() {
    clearMakeupOptions();
    if (worker_ || !department_.schedule() || makeupSession_->currentIndex() < 0)
        return;
    const auto index = static_cast<std::size_t>(makeupSession_->currentData().toULongLong());
    try {
        makeupOptions_ = department_.suggestMakeup(index);
        const auto &problem = department_.dataset()->problem;
        const auto &session = problem.sessions.at(index);
        for (const auto &option : makeupOptions_) {
            const int start = option.replacement.slot % timetablex::UNITS_PER_DAY;
            addRow(makeupTable_, {dayName(option.replacement.slot / timetablex::UNITS_PER_DAY),
                timeAt(start), timeAt(start + session.durationUnits),
                display(problem.rooms.at(option.replacement.room).name),
                QString::number(option.penalty.total())});
        }
        makeupTable_->resizeColumnsToContents();
        for (int column = 0; column < makeupTable_->columnCount(); ++column)
            makeupTable_->setColumnWidth(column, makeupTable_->columnWidth(column) + 24);
        makeupStatus_->setText(makeupOptions_.empty()
            ? QString("No later feasible replacement this week. The timetable is unchanged.")
            : count(makeupOptions_.size()) + " feasible options, best preference score first. Select a row to confirm. The timetable is unchanged.");
    } catch (const std::exception &error) {
        clearMakeupOptions();
        makeupStatus_->setText("Cannot find options: " + QString::fromUtf8(error.what()));
    }
}

void MainWindow::confirmMakeup() {
    const int row = makeupTable_->currentRow();
    if (worker_ || !department_.schedule() || makeupSession_->currentIndex() < 0 ||
        row < 0 || static_cast<std::size_t>(row) >= makeupOptions_.size() ||
        makeupTable_->selectedItems().isEmpty())
        return;
    const auto index = static_cast<std::size_t>(makeupSession_->currentData().toULongLong());
    const auto replacement = makeupOptions_.at(static_cast<std::size_t>(row)).replacement;
    const auto &problem = department_.dataset()->problem;
    const int start = replacement.slot % timetablex::UNITS_PER_DAY;
    const QString description = dayName(replacement.slot / timetablex::UNITS_PER_DAY) + " " +
        timeAt(start) + "-" + timeAt(start + problem.sessions.at(index).durationUnits) + " | " +
        display(problem.rooms.at(replacement.room).name);
    QMessageBox dialog(QMessageBox::Question, "Confirm make-up class",
        "Replace: " + makeupSession_->currentText() + "\n\nWith: " + description +
        "\n\nOnly this occurrence will move. Other classes stay fixed.",
        QMessageBox::Yes | QMessageBox::No, this);
    dialog.setTextFormat(Qt::PlainText);
    dialog.setDefaultButton(QMessageBox::No);
    if (dialog.exec() != QMessageBox::Yes) {
        makeupStatus_->setText("Confirmation declined. The timetable is unchanged.");
        return;
    }
    try {
        department_.confirmMakeup(index, replacement);
        refreshSchedule();
        refreshMakeup();
        const auto &result = *department_.schedule();
        makeupStatus_->setText("Make-up confirmed: " + description + ". All other classes are unchanged.");
        generationStatus_->setText("Timetable revised by a confirmed make-up. " +
            count(result.placements.size()) + " validated sessions; 0 hard-constraint violations.\nCurrent preference penalty: " +
            QString::number(result.preferencePenalty.total()) + "\nPrevious global optimization certificate no longer applies.");
        statusBar()->showMessage("Make-up confirmed and timetable validated");
    } catch (const std::exception &error) {
        clearMakeupOptions();
        makeupStatus_->setText("Cannot confirm replacement: " + QString::fromUtf8(error.what()));
    }
}
