#define _USE_MATH_DEFINES

#include <algorithm>
#include <vector>
#include <sstream>
#include <iostream>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "../src/game/collision_detector.h"

using namespace std::literals;

using Catch::Matchers::WithinAbs;

using namespace collision_detector;

namespace Catch {
template<>
struct StringMaker<collision_detector::GatheringEvent> {
  static std::string convert(collision_detector::GatheringEvent const& value) {
      std::ostringstream tmp;
      tmp << "(" << value.gatherer_id << "," << value.item_id << "," << value.sq_distance << "," << value.time << ")";

      return tmp.str();
  }
};
}  // namespace Catch

namespace {

constexpr double EPS = 1e-10;

class TestProvider : public collision_detector::ItemGathererProvider {
public:
    TestProvider(std::vector<collision_detector::Item> items,
                 std::vector<collision_detector::Gatherer> gatherers)
        : items_(std::move(items))
        , gatherers_(std::move(gatherers))
        {}

    size_t ItemsCount() const override
    {
        return items_.size();
    }

    collision_detector::Item GetItem(size_t idx) const override
    {
        return items_.at(idx);
    }

    size_t GatherersCount() const override
    {
        return gatherers_.size();
    }

    collision_detector::Gatherer GetGatherer(size_t idx) const override
    {
        return gatherers_.at(idx);
    }

private:
    std::vector<collision_detector::Item> items_;
    std::vector<collision_detector::Gatherer> gatherers_;
};

const collision_detector::GatheringEvent* FindEvent(
    const std::vector<collision_detector::GatheringEvent>& events,
    size_t item_id,
    size_t gatherer_id) 
{
    auto it = std::find_if(events.begin(), events.end(),
                           [item_id, gatherer_id](const collision_detector::GatheringEvent& e) {
                               return e.item_id == item_id && e.gatherer_id == gatherer_id;
                           });

    return it == events.end() ? nullptr : &*it;
}

// Вспомогательная функция для проверки времени
bool AreEventsChronological(const std::vector<GatheringEvent>& events) {
    for (size_t i = 1; i < events.size(); ++i) {
        if (events[i-1].time > events[i].time + EPS) {
            return false;
        }
    }
    return true;
}

}

TEST_CASE("FindGatherEvents handles empty collections", "[collision][empty]") {
    SECTION("Empty items and empty gatherers") {
        TestProvider provider({}, {});
        auto events = FindGatherEvents(provider);
        REQUIRE(events.empty());
    }
    
    SECTION("Empty items only") {
        TestProvider provider({}, {Gatherer{{0,0}, {10,0}, 1.0}});
        auto events = FindGatherEvents(provider);
        REQUIRE(events.empty());
    }
    
    SECTION("Empty gatherers only") {
        TestProvider provider({Item{{5,0}, 1.0}}, {});
        auto events = FindGatherEvents(provider);
        REQUIRE(events.empty());
    }
}

TEST_CASE("FindGatherEvents detects direct hit", "[collision][direct]") {
    SECTION("Gatherer moves directly through item center") {
        // Собиратель движется по оси X от 0 до 10
        // Предмет в точке (5, 0) с радиусом 1
        TestProvider provider(
            {Item{{5, 0}, 1.0}},
            {Gatherer{{0, 0}, {10, 0}, 1.0}}
        );
        
        auto events = FindGatherEvents(provider);
        REQUIRE(events.size() == 1);
        
        CHECK(events[0].gatherer_id == 0);
        CHECK(events[0].item_id == 0);
        CHECK_THAT(events[0].time, WithinAbs(0.5, EPS));
        CHECK_THAT(events[0].sq_distance, WithinAbs(0.0, EPS));
    }
    
    SECTION("Multiple items on the path") {
        TestProvider provider(
            {
                Item{{2, 0}, 1.0}, 
                Item{{8, 0}, 1.0},
                Item{{5, 0}, 1.0},
                Item{{5, 18}, 1.0},
            },
            {
                Gatherer{{0, 0}, {10, 0}, 1.0}
            }
        );
        
        auto events = FindGatherEvents(provider);
        REQUIRE(events.size() == 3);
        
        // Проверяем хронологический порядок
        CHECK(AreEventsChronological(events));
        
        // Проверяем времена (должны быть в порядке возрастания)
        CHECK(events[0].item_id == 0);
        CHECK_THAT(events[0].time, WithinAbs(0.2, EPS));
        CHECK_THAT(events[0].sq_distance, WithinAbs(0.0, EPS));

        CHECK(events[1].item_id == 2);
        CHECK_THAT(events[1].time, WithinAbs(0.5, EPS));
        CHECK_THAT(events[1].sq_distance, WithinAbs(0.0, EPS));
        
        CHECK(events[2].item_id == 1);
        CHECK_THAT(events[2].time, WithinAbs(0.8, EPS));
        CHECK_THAT(events[2].sq_distance, WithinAbs(0.0, EPS));
    }
}

TEST_CASE("FindGatherEvents handles offset collisions", "[collision][offset]") {
    SECTION("Item is offset from the path") {
        // Собиратель должен задеть предмет
        TestProvider provider(
            {Item{{5, 2}, 2.0}},
            {Gatherer{{0, 0}, {10, 0}, 1.0}}
        );
        
        auto events = FindGatherEvents(provider);
        REQUIRE(events.size() == 1);
        
        CHECK_THAT(events[0].sq_distance, WithinAbs(4.0, EPS)); // 2^2
        CHECK_THAT(events[0].time, WithinAbs(0.5, EPS));
    }
    
    SECTION("Item is too far to collide") {
        // Предмет далеко от траектории
        TestProvider provider(
            {Item{{5, 3.0}, 1.0}},
            {Gatherer{{0, 0}, {10, 0}, 1.0}}
        );
        
        auto events = FindGatherEvents(provider);
        REQUIRE(events.empty());
    }
}

TEST_CASE("FindGatherEvents handles non-moving gatherer", "[collision][stationary]") {
    SECTION("Gatherer doesn't move - no collisions") {
        TestProvider provider(
            {Item{{5, 0}, 1.0}},
            {Gatherer{{0, 0}, {0, 0}, 1.0}}  // start == end
        );
        
        auto events = FindGatherEvents(provider);
        REQUIRE(events.empty());
    }
}

TEST_CASE("FindGatherEvents handles multiple gatherers", "[collision][multiple]") {
    SECTION("Two gatherers collecting different items") {
        TestProvider provider(
            {
                Item{{5, 0}, 1.0},
                Item{{5, 0}, 1.0}
            }, // Два предмета в одной точке
            {
                Gatherer{{0, 0}, {10, 0}, 1.0},
                Gatherer{{0, 1}, {10, 1}, 1.0}
            }
        );
        
        auto events = FindGatherEvents(provider);
        REQUIRE(events.size() == 4);
        
        // Каждый собиратель должен собрать свой предмет
        CHECK(FindEvent(events, 0, 0) != nullptr);
        CHECK(FindEvent(events, 1, 1) != nullptr);
    }
    
    SECTION("Both gatherers can collect same item") {
        TestProvider provider(
            {
                Item{{5, 0}, 1.0}
            },
            {
                Gatherer{{0, 0}, {10, 0}, 1.0},
                Gatherer{{0, 1}, {10, 1}, 1.0}
            }
        );
        
        auto events = FindGatherEvents(provider);
        REQUIRE(events.size() == 2);
        
        // Оба собирателя должны собрать один и тот же предмет
        CHECK(FindEvent(events, 0, 0) != nullptr);
        CHECK(FindEvent(events, 0, 1) != nullptr);
    }
}

TEST_CASE("FindGatherEvents handles diagonal movement", "[collision][diagonal]") {
    SECTION("Diagonal gatherer movement") {
        TestProvider provider(
            {
                Item{{5, 5}, 1.0}
            },
            {
                Gatherer{{0, 0}, {10, 10}, 1.0}
            }
        );
        
        auto events = FindGatherEvents(provider);
        REQUIRE(events.size() == 1);
        
        // Время должно быть 0.5, тк половина пути
        CHECK_THAT(events[0].time, WithinAbs(0.5, EPS));
        // Расстояние должно быть 0, тк центр на линии
        CHECK_THAT(events[0].sq_distance, WithinAbs(0.0, EPS));
    }
    SECTION("gatherer movement to item") {
        TestProvider provider(
            {
                Item{{5, 0}, 1.0}
            },
            {
                Gatherer{{0, 0}, {5, 0}, 1.0}
            }
        );
        
        auto events = FindGatherEvents(provider);
        REQUIRE(events.size() == 1);
        
        // Время должно быть 0.5, тк половина пути
        CHECK_THAT(events[0].time, WithinAbs(1, EPS));
        // Расстояние должно быть 0, тк центр на линии
        CHECK_THAT(events[0].sq_distance, WithinAbs(0.0, EPS));
    }
}

