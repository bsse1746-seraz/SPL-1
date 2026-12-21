# M9.2 - Qt GUI Foundation

## 1. Objective

Introduce a graphical desktop interface without rewriting the
existing scheduling algorithms or removing the console application.

## 2. Why Qt?

Qt provides C++ widgets, layouts, event handling, file dialogs
and facilities suitable for future PDF export.

TimeTableX uses Qt 6 Widgets with its existing C++17 backend.

## 3. Architecture

Both timetablex.exe and timetablex_gui.exe link to timetablex_core.

The core library contains scheduling, optimization, validation,
session generation, make-up scheduling and CSV processing.

The GUI is a presentation layer, not a second scheduling engine.

## 4. Important Qt concepts

- QApplication manages the application event loop.
- QMainWindow provides the main desktop window.
- QWidget is the base class for visual interface components.
- Layout managers arrange widgets and support resizing.
- QStackedWidget holds multiple pages and displays one at a time.
- Signals and slots connect user actions to application behavior.

For example, clicking a navigation button changes the visible page
without restarting the application.

## 5. Event-driven programming

Unlike the console menu, which waits for sequential input,
the GUI responds to events such as clicks and window resizing.

The Qt event loop dispatches these events to the relevant handlers.

## 6. Build integration

TIMETABLEX_BUILD_GUI is an optional CMake setting, disabled by default.

When enabled, CMake locates Qt6 Widgets and creates the GUI executable.
The existing CLI and its regression tests remain available.

GUI source files:

- src/gui/main.cpp
- src/gui/MainWindow.hpp
- src/gui/MainWindow.cpp

The Windows GUI build script is scripts/build-gui.ps1.

## 7. Verified acceptance

Date: 21 December 2026
Implementation commit: 6798420

- Independent Qt smoke test passed.
- GUI compilation and launch passed.
- All nine navigation pages accessible.
- Dashboard rendering and window resizing passed.
- All 11 manual GUI checks passed.
- All 275 existing regression tests passed.
- Scheduling engine source logic remained unchanged.

## 8. Limitations

The current pages are navigation placeholders.
The dashboard does not yet display imported department data.
Scheduling and make-up services are not yet connected to the GUI.
PDF export is planned.
The Windows build script assumes MSYS2 is installed at C:\msys64.

## 9. Viva questions

Q: Why did you choose Qt?
A: It provides native C++ desktop interface components and allows
the existing scheduling engine to be reused.

Q: Did you rewrite the scheduling algorithm for the GUI?
A: No. Both applications link to the same core static library.

Q: What is event-driven programming?
A: Program behavior is triggered by events such as button clicks.

Q: What is QStackedWidget?
A: A container that holds multiple pages and displays one at a time.

Q: Why is Qt an optional dependency?
A: The console application and scheduling tests should remain
buildable without installing graphical interface libraries.

Q: Does the GUI currently generate timetables?
A: Not yet. M9.2 establishes the window and navigation.
Functional scheduling integration is a later milestone.
