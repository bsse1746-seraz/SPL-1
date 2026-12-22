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

#include <exception>
#include <filesystem>
#include <vector>

namespace {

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
        auto *page = new QWidget;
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

            auto *button = new QPushButton("Import department folder");
            button->setObjectName("importButton");
            body->addWidget(button);
            connect(button, &QPushButton::clicked, this, &MainWindow::importDepartment);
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
        } else {
            auto *message = new QLabel("This page is reserved for a subsequent implementation milestone.");
            message->setWordWrap(true);
            body->addWidget(message);
            body->addStretch();
        }

        pages->addWidget(page);
    }

    connect(nav, &QListWidget::currentRowChanged, pages, &QStackedWidget::setCurrentIndex);
    nav->setCurrentRow(0);
    statusBar()->showMessage("No department loaded");

    setStyleSheet(R"(
        QMainWindow, QStackedWidget { background: #f1f5f9; }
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
        #importButton:focus { border: 2px solid #142238; }
        QTableWidget { background: white; alternate-background-color: #f8fafc; color: #142238; gridline-color: #dbe3ed; border: 1px solid #dbe3ed; selection-background-color: #2563eb; selection-color: white; }
        QHeaderView::section { background: #e2e8f0; color: #142238; padding: 6px; border: 1px solid #dbe3ed; font-weight: bold; }
        QStatusBar { background: #e2e8f0; color: #142238; }
    )");
}

void MainWindow::importDepartment() {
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
