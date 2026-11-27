#include "dispatch/scheduler.hpp"

#include <stdexcept>
#include <utility>

namespace dispatch {

Scheduler::Scheduler(warehouse::Inventory& inventory,
                     std::unique_ptr<DispatchPolicy> policy,
                     audit::Trace& trace)
    : inventory_(inventory), policy_(std::move(policy)), trace_(trace) {
    if (!policy_) {
        throw std::invalid_argument("dispatch policy cannot be null");
    }
}

DispatchDecision Scheduler::submit(const warehouse::Order& order) {
    if (!warehouse::valid_order(order)) {
        return {false, order.id, {}, "invalid order"};
    }
    const auto candidates = inventory_.available_for(order);
    if (candidates.empty()) {
        return {false, order.id, {}, "no eligible station"};
    }
    const auto selected = policy_->select(order, candidates);
    if (!selected) {
        return {false, order.id, {}, "policy did not select a station"};
    }
    const std::string event = "DISPATCH " + order.id + " " + *selected;
    DispatchDecision decision{true, order.id, *selected, "accepted"};
    if (!inventory_.reserve(order, *selected)) {
        return {false, order.id, {}, "selected station is unavailable"};
    }
    trace_.append(event);
    return decision;
}

std::vector<DispatchDecision> Scheduler::submit_all(
    const std::vector<warehouse::Order>& orders) {
    std::vector<DispatchDecision> decisions;
    decisions.reserve(orders.size());
    for (const auto& order : orders) {
        decisions.push_back(submit(order));
    }
    return decisions;
}

bool Scheduler::complete(const std::string& station_id,
                         const std::string& order_id,
                         std::string& failure_reason) {
    const std::string event = "COMPLETE " + order_id + " " + station_id;
    if (!inventory_.finish(station_id, order_id)) {
        failure_reason = "station is not handling the requested order";
        return false;
    }
    trace_.append(event);
    failure_reason.clear();
    return true;
}

const warehouse::Inventory& Scheduler::inventory() const { return inventory_; }

const audit::Trace& Scheduler::trace() const { return trace_; }

}  // namespace dispatch
