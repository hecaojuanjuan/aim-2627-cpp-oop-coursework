#include "dispatch/policy.hpp"

#include <algorithm>
#include <stdexcept>

namespace dispatch {
namespace {

class PriorityPolicy final : public DispatchPolicy {
public:
    std::string name() const override;
    std::optional<std::string> select(
        const warehouse::Order& order,
        const std::vector<warehouse::PickStation>& candidates) const override;
};

class StockPolicy final : public DispatchPolicy {
public:
    std::string name() const override;
    std::optional<std::string> select(
        const warehouse::Order& order,
        const std::vector<warehouse::PickStation>& candidates) const override;
};

}  // namespace

std::unique_ptr<DispatchPolicy> make_policy(const std::string& name) {
    if (name == "priority") {
        return std::make_unique<PriorityPolicy>();
    }
    if (name == "stock") {
        return std::make_unique<StockPolicy>();
    }
    throw std::invalid_argument("unknown dispatch policy: " + name);
}

std::string PriorityPolicy::name() const { return "priority"; }

std::optional<std::string> PriorityPolicy::select(
    const warehouse::Order&,
    const std::vector<warehouse::PickStation>& candidates) const {
    if (candidates.empty()) {
        return std::nullopt;
    }
    return candidates.front().id;
}

std::string StockPolicy::name() const { return "stock"; }

std::optional<std::string> StockPolicy::select(
    const warehouse::Order&,
    const std::vector<warehouse::PickStation>& candidates) const {
    const auto best = std::max_element(
        candidates.begin(), candidates.end(),
        [](const warehouse::PickStation& left, const warehouse::PickStation& right) {
            if (left.stock != right.stock) {
                return left.stock < right.stock;
            }
            return left.id > right.id;
        });
    if (best == candidates.end()) {
        return std::nullopt;
    }
    return best->id;
}

}  // namespace dispatch
