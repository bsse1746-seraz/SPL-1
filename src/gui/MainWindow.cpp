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

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    setWindowTitle("TimeTableX | Academic Scheduling System");
    resize(1100, 700);
    setMinimumSize(720, 480);
    auto *root = new QWidget(this);
    setCentralWidget(root);
    auto *layout = new QHBoxLayout(root);
    layout->setContentsMargins(0,0,0,0);
    layout->setSpacing(0);
    auto *sidebar = new QWidget;
    sidebar->setObjectName("sidebar");
    sidebar->setFixedWidth(210);
    auto *side = new QVBoxLayout(sidebar);
    auto *brand = new QLabel("TimeTableX");
    brand->setObjectName("brand");
    side->addWidget(brand);
    auto *nav = new QListWidget;
    const QStringList names{"Dashboard", "Teachers", "Courses", "Batches", "Rooms", "Generate", "Timetable", "Make-up", "Export"};
    nav->addItems(names);
    side->addWidget(nav, 1);
    side->addWidget(new QLabel("IIT | University of Dhaka"));
    layout->addWidget(sidebar);
    auto *pages = new QStackedWidget;
    layout->addWidget(pages, 1);
    for (int i=0; i<names.size(); ++i) {
        auto *page = new QWidget;
        auto *body = new QVBoxLayout(page);
        body->setContentsMargins(28,24,28,24);
        auto *heading = new QLabel(names.at(i));
        heading->setObjectName("heading");
        body->addWidget(heading);
        if (i == 0) {
            body->addWidget(new QLabel("Manage your academic timetable"));
            auto *grid = new QGridLayout;
            const QStringList metrics{"Teachers", "Courses", "Batches", "Rooms"};
            for (int j=0; j<metrics.size(); ++j) {
                auto *card = new QFrame;
                card->setObjectName("card");
                auto *content = new QVBoxLayout(card);
                content->addWidget(new QLabel(metrics.at(j)));
                auto *value = new QLabel("0");
                value->setObjectName("heading");
                content->addWidget(value);
                grid->addWidget(card,j/2,j%2);
            }
            body->addLayout(grid);
            body->addWidget(new QLabel("No department data loaded. Import will be enabled in M9.3."));
        } else {
            auto *message = new QLabel("This page is reserved for a subsequent implementation milestone.");
            message->setWordWrap(true);
            body->addWidget(message);
        }
        body->addStretch();
        pages->addWidget(page);
    }
    connect(nav, &QListWidget::currentRowChanged, pages, &QStackedWidget::setCurrentIndex);
    nav->setCurrentRow(0);
    statusBar()->showMessage("GUI foundation | No department loaded");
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
        QStatusBar { background: #e2e8f0; color: #142238; }
    )");
}
