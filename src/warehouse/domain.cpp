#include "warehouse/domain.hpp"

#include "app/cli.hpp"

#include <stdexcept>

namespace warehouse {
namespace {

bool can_reserve(const PickStation& station, int quantity) {
    return station.robot_state == RobotState::idle && station.stock >= quantity;
}

}  // namespace

bool valid_order(const Order& order) {
    return order.quantity > 0 && app::valid_order_id(order.id) &&
           app::valid_sku(order.sku);
}

void Inventory::add_station(const std::string& station_id, int stock) {
    if (!app::valid_station_id(station_id) || stock < 0) {
        throw std::invalid_argument("invalid station id or stock");
    }
    const auto result = stations_.try_emplace(
        station_id, PickStation{station_id, stock, RobotState::idle, {}});
    if (!result.second) {
        throw std::invalid_argument("station already exists");
    }
}

std::optional<PickStation> Inventory::station(
    const std::string& station_id) const {
    const auto found = stations_.find(station_id);
    if (found == stations_.end()) {
        return std::nullopt;
    }
    return found->second;
}

std::vector<PickStation> Inventory::stations() const {
    std::vector<PickStation> result;
    result.reserve(stations_.size());
    for (const auto& entry : stations_) {
        result.push_back(entry.second);
    }
    return result;
}

std::vector<PickStation> Inventory::available_for(const Order& order) const {
    std::vector<PickStation> result;
    if (!valid_order(order)) {
        return result;
    }
    for (const auto& entry : stations_) {
        if (can_reserve(entry.second, order.quantity)) {
            result.push_back(entry.second);
        }
    }
    return result;
}

bool Inventory::reserve(const Order& order, const std::string& station_id) {
    if (!valid_order(order)) {
        return false;
    }
    const auto found = stations_.find(station_id);
    if (found == stations_.end() || !can_reserve(found->second, order.quantity)) {
        return false;
    }
    auto& station = found->second;
    station.current_order_id = order.id;
    station.stock -= order.quantity;
    station.robot_state = RobotState::busy;
    return true;
}

bool Inventory::finish(const std::string& station_id,
                       const std::string& order_id) {
    const auto found = stations_.find(station_id);
    if (found == stations_.end()) {
        return false;
    }
    auto& station = found->second;
    if (station.robot_state != RobotState::busy || station.current_order_id != order_id) {
        return false;
    }
    station.current_order_id.clear();
    station.robot_state = RobotState::idle;
    return true;
}

}  // namespace warehouse
