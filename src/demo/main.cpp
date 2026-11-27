#include "app/contracts.hpp"
#include "audit/trace.hpp"
#include "dispatch/policy.hpp"
#include "dispatch/scheduler.hpp"
#include "warehouse/domain.hpp"

#include <iostream>
#include <string>

int main() {
    std::cout << app::version << '\n';
    warehouse::Inventory inventory;
    inventory.add_station("S1", 3);
    inventory.add_station("S2", 2);
    audit::Trace trace;
    dispatch::Scheduler scheduler(
        inventory, dispatch::make_policy("priority"), trace);

    const auto first = scheduler.submit({"O1", "SKU-A", 1});
    scheduler.submit_all({{"O2", "SKU-A", 1}, {"O3", "SKU-A", 2}});
    std::string failure;
    if (!first.accepted || !scheduler.complete(first.station_id, first.order_id, failure)) {
        std::cerr << (first.accepted ? failure : first.reason) << '\n';
        return 1;
    }
    for (const auto& event : trace.events()) {
        std::cout << event.text << '\n';
    }
    return 0;
}
