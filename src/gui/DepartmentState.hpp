#pragma once

#include "timetablex/io/DepartmentCsv.hpp"
#include "timetablex/app/SchedulingService.hpp"
#include "timetablex/app/MakeupService.hpp"
#include "timetablex/core/Validator.hpp"

#include <filesystem>
#include <fstream>
#include <optional>
#include <stdexcept>
#include <utility>

// One validated department snapshot, shared by all GUI pages.
// Import into a temporary dataset first; a failed import leaves the old one intact.
class DepartmentState {
public:
    const timetablex::DepartmentDataset *dataset() const noexcept {
        return dataset_ ? &*dataset_ : nullptr;
    }

    void importDirectory(const std::filesystem::path &directory) {
        auto teachers = open(directory, "teachers.csv");
        auto rooms = open(directory, "rooms.csv");
        auto groups = open(directory, "groups.csv");
        auto courses = open(directory, "courses.csv");
        auto candidate = timetablex::loadDepartmentCSV(teachers, rooms, groups, courses);
        dataset_ = std::move(candidate);
        schedule_.reset(); // Only successful replacement invalidates the old timetable.
    }

    const timetablex::ScheduleResult *schedule() const noexcept {
        return schedule_ ? &*schedule_ : nullptr;
    }

    void clearSchedule() noexcept { schedule_.reset(); }

    void publishSchedule(timetablex::ScheduleResult result) {
        if (!dataset_ || !result.found ||
            !timetablex::validate(dataset_->problem, result.placements))
            throw std::invalid_argument("Cannot publish an invalid timetable");
        schedule_ = std::move(result);
    }

    std::vector<timetablex::MakeupOption> suggestMakeup(std::size_t index) const {
        if (!dataset_ || !schedule_)
            throw std::logic_error("Generate a timetable first");
        return timetablex::MakeupService{}.suggest(dataset_->problem, schedule_->placements, index);
    }

    void confirmMakeup(std::size_t index, timetablex::Placement replacement) {
        if (!dataset_ || !schedule_)
            throw std::logic_error("Generate a timetable first");
        // The prior global optimization certificate and search counters do not
        // describe the revised timetable. Validate and score a fresh result.
        timetablex::ScheduleResult revised;
        revised.placements = timetablex::MakeupService{}.confirm(
            dataset_->problem, schedule_->placements, index, replacement);
        revised.preferencePenalty = timetablex::scoreTimetable(dataset_->problem, revised.placements);
        revised.found = true;
        publishSchedule(std::move(revised));
    }

private:
    static std::ifstream open(const std::filesystem::path &directory, const char *name) {
        // Native filesystem paths support Unicode directory names on Windows.
        std::ifstream input(directory / name, std::ios::binary);
        if (!input)
            throw std::invalid_argument(std::string("Cannot open department file: ") + name);
        return input;
    }

    std::optional<timetablex::DepartmentDataset> dataset_;
    std::optional<timetablex::ScheduleResult> schedule_;
};
