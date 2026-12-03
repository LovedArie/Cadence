// The Viewer screen as words (UC-12, UC-15) and the Share screen's
// helpers. Wording that depends on a rule is tested here, not in QML.
#include "catch.hpp"

#include "AppTestSupport.h"
#include "vm/ShareVM.h"

using namespace cadence;
using namespace cadence::test;

namespace {

const Date kToday = Date::fromYmd(2026, 12, 3);

struct Rig {
    Rig() : words(sourcePath("data/words/bip39-english.txt"))
    {
        service.setToday(kToday);
        REQUIRE(service.loadSample(sourcePath("tests/fixtures/maya.json")));
        sharing = std::make_unique<Sharing>(&service, &words, QString());
        vm = std::make_unique<ShareVM>(sharing.get(), &service);
    }
    WordCode words;
    CycleService service;
    std::unique_ptr<Sharing> sharing;
    std::unique_ptr<ShareVM> vm;
};

QVariantMap all()
{
    return {{QStringLiteral("period"), true}, {QStringLiteral("predict"), true},
            {QStringLiteral("phase"), true},  {QStringLiteral("fertile"), true},
            {QStringLiteral("body"), true},   {QStringLiteral("feel"), true},
            {QStringLiteral("signals"), true}};
}

} // namespace

TEST_CASE("viewer card: shows the shared layers in plain words, and nothing else")
{
    Rig rig;
    const QVariantMap full = rig.vm->preview(all(), QStringLiteral("Alex"));
    CHECK(full.value(QStringLiteral("title")).toString() == QStringLiteral("Maya’s cycle"));
    CHECK(full.value(QStringLiteral("shared")).toBool());
    CHECK(full.value(QStringLiteral("phaseLabel")).toString().length() > 0);
    CHECK(full.value(QStringLiteral("cycleDayText")).toString().startsWith(QLatin1String("Cycle day ")));
    CHECK(full.value(QStringLiteral("nextText")).toString().startsWith(QLatin1String("Likely ")));
    CHECK(full.value(QStringLiteral("aheadText")).toString().startsWith(QLatin1String("After that: ")));
    // Fertile days never appear without the reminder of what they are not.
    CHECK(full.value(QStringLiteral("fertileText")).toString().endsWith(QLatin1String("An estimate, not birth control.")));
    CHECK(full.value(QStringLiteral("cells")).toList().size() == 42);
    CHECK(full.value(QStringLiteral("weekdays")).toList().size() == 7);
    CHECK(full.value(QStringLiteral("monthTitle")).toString() == QLatin1String("December 2026"));
    CHECK(full.value(QStringLiteral("footer")).toString() == QLatin1String("Maya chooses what you see. Updated once a day."));
    CHECK_FALSE(full.contains(QStringLiteral("staleText")));
    int today = 0;
    for (const QVariant &cell : full.value(QStringLiteral("cells")).toList()) {
        today += cell.toMap().value(QStringLiteral("today")).toBool() ? 1 : 0;
        CHECK_FALSE(cell.toMap().value(QStringLiteral("spoken")).toString().isEmpty()); // for screen readers
    }
    CHECK(today == 1);

    // Phase only: the name and the general card, no cycle day, no calendar.
    const QVariantMap phase = rig.vm->preview({{QStringLiteral("phase"), true}}, QString());
    CHECK(phase.contains(QStringLiteral("phaseText")));
    for (const char *absent : {"cycleDayText", "nextText", "fertileText", "cells", "body", "feel", "signals"})
        CHECK_FALSE(phase.contains(QLatin1String(absent)));
}

TEST_CASE("viewer card: stopped, paused and expired read the same; a new invite reads differently")
{
    const QVariantMap off = viewerCard(std::nullopt, QStringLiteral("Maya"), kToday, false);
    CHECK_FALSE(off.value(QStringLiteral("shared")).toBool());
    CHECK(off.value(QStringLiteral("offTitle")).toString() == QLatin1String("Not shared right now"));
    CHECK(off.value(QStringLiteral("offText")).toString() == QLatin1String("Maya decides what to share and when."));
    // No reason and no date anywhere in it.
    for (auto it = off.begin(); it != off.end(); ++it) {
        const QString text = it.value().toString().toLower();
        for (const char *word : {"stop", "pause", "expire", "since", "ago", "2026"})
            CHECK_FALSE(text.contains(QLatin1String(word)));
    }

    const QVariantMap waiting = viewerCard(std::nullopt, QStringLiteral("Maya"), kToday, true);
    CHECK(waiting.value(QStringLiteral("offTitle")).toString() == QLatin1String("Nothing to show yet"));
    CHECK(waiting.value(QStringLiteral("offText")).toString().contains(QLatin1String("when Maya next opens Cadence")));

    const QVariantMap nameless = viewerCard(std::nullopt, QString(), kToday, false);
    CHECK(nameless.value(QStringLiteral("title")).toString() == QLatin1String("Their cycle"));
    CHECK(nameless.value(QStringLiteral("offText")).toString().startsWith(QLatin1String("She decides")));
}

TEST_CASE("viewer card: a late period is 'later than usual'; an old snapshot says how old")
{
    SharedView view;
    view.name = "Maya";
    view.updated = kToday - 3;
    view.late = true;
    view.layers = {"predict"};
    const QVariantMap card = viewerCard(view, QStringLiteral("Maya"), kToday, false);
    CHECK(card.value(QStringLiteral("nextText")).toString() == QLatin1String("Later than usual"));
    CHECK(card.value(QStringLiteral("staleText")).toString() == QLatin1String("Last updated 3 days ago."));
    view.updated = kToday - 2;
    CHECK_FALSE(viewerCard(view, QStringLiteral("Maya"), kToday, false).contains(QStringLiteral("staleText")));

    // Temperature and tests: at most the last five readings, in words.
    view.markers.emplace();
    for (int i = 0; i < 7; ++i) {
        SharedSignal s;
        s.day = kToday - 7 + i;
        s.temp = 36.4 + 0.01 * i;
        view.markers->push_back(s);
    }
    view.markers->back().lh = LhTest::Positive;
    view.markers->back().mucus = Mucus::EggWhite;
    const QVariantList rows = viewerCard(view, QStringLiteral("Maya"), kToday, false).value(QStringLiteral("signals")).toList();
    REQUIRE(rows.size() == 5);
    CHECK(rows.last().toMap().value(QStringLiteral("text")).toString()
          == QStringLiteral("36.46 °C · ovulation test positive · egg-white mucus"));
}

TEST_CASE("share screen: presets, switches and the words for a scope")
{
    Rig rig;
    ShareVM &vm = *rig.vm;
    CHECK(vm.scopeRows(QVariantMap()).size() == 7);
    CHECK(vm.scopeEmpty(QVariantMap()));
    CHECK(vm.scopeEmpty({{QStringLiteral("nonsense"), true}}));
    CHECK_FALSE(vm.scopeEmpty(vm.preset(QStringLiteral("dates"))));
    for (const char *id : {"dates", "pred", "support"})
        CHECK(vm.presetOf(vm.preset(QLatin1String(id))) == QLatin1String(id));
    CHECK(vm.presetOf(all()).isEmpty());
    CHECK(vm.sees(vm.preset(QStringLiteral("pred"))) == QLatin1String("period days and predictions"));
    CHECK(vm.sees(all()) == QStringLiteral("period days, predictions, today’s phase, possible fertile days, body signs, feelings and temperature and tests"));

    // Without a server nothing can be created, whatever the screen sends.
    CHECK_FALSE(vm.available());
    CHECK(vm.create(QStringLiteral("Alex"), QStringLiteral("Partner"), all(), 0).isEmpty());
    vm.setServer(QStringLiteral("nonsense"));
    CHECK(vm.message().startsWith(QStringLiteral("That doesn’t look like a server address")));
    vm.setServer(QStringLiteral("http://127.0.0.1:1"));
    CHECK(vm.message().contains(QLatin1String("testing only")));
    CHECK(vm.available());
    CHECK(vm.create(QStringLiteral("  "), QStringLiteral("Partner"), all(), 0).isEmpty()); // no name
    CHECK(vm.create(QStringLiteral("Alex"), QStringLiteral("Partner"), QVariantMap(), 0).isEmpty()); // nothing to share

    const QString id = vm.create(QStringLiteral("Alex"), QStringLiteral("Partner"), vm.preset(QStringLiteral("dates")), 30);
    REQUIRE(id.size() == 32);
    REQUIRE(vm.shares().size() == 1);
    const QVariantMap row = vm.shares().first().toMap();
    CHECK(row.value(QStringLiteral("status")).toString() == QLatin1String("invited"));
    CHECK(row.value(QStringLiteral("sees")).toString() == QLatin1String("period days"));
    CHECK(row.value(QStringLiteral("code")).toString().split(QLatin1Char(' ')).size() == 6);
    CHECK(row.value(QStringLiteral("fingerprint")).toString().isEmpty()); // no one accepted yet
    CHECK_FALSE(row.value(QStringLiteral("checkIn")).toBool());
    CHECK(vm.scopeOf(id) == vm.preset(QStringLiteral("dates")));
    CHECK(vm.activity().first().toMap().value(QStringLiteral("text")).toString() == QLatin1String("Invited Alex: period days."));

    vm.setScope(id, QVariantMap()); // an empty scope is refused, not saved
    CHECK(vm.scopeOf(id) == vm.preset(QStringLiteral("dates")));
    vm.stop(id);
    CHECK(vm.shares().isEmpty());
}
