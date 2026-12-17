#pragma once
#include "game.h"
#define WORD(method, ru, en)                                                                                 \
    QString Game::method(int i) const {                                                                      \
        return word(ru, en, i);                                                                              \
    }
WORD(race, "Люди|Эльфы|Дворфы|Орки", "Humans|Elves|Dwarves|Orcs")
WORD(biome,
     "Океан|Мелководье|Река|Озеро|Пляж|Равнина|Лес|Холмы|Горы|Пустыня|Саванна|Болото|Тундра|Снег|Джунгли|"
     "Вулкан|Чаролесье|Кристаллы|Грибница",
     "Ocean|Shallows|River|Lake|Beach|Plains|Forest|Hills|Mountains|Desert|Savanna|Marsh|Tundra|Snow|Jungle|"
     "Volcano|Fey woods|Crystal|Mycelium")
WORD(resource, "Дерево|Камень|Железо|Золото|Глина|Пища|Рыба|Зерно|Овощи|Ткань|Инструменты|Самоцветы|Мана",
     "Wood|Stone|Iron|Gold|Clay|Food|Fish|Grain|Vegetables|Cloth|Tools|Gems|Mana")
WORD(building,
     "Дом|Склад|Ферма|Колодец|Лесопилка|Шахта|Мастерская|Рынок|Библиотека|Храм|Школа|Больница|Порт|Дворец|"
     "Дорога|Мост|Сад",
     "House|Storehouse|Farm|Well|Sawmill|Mine|Workshop|Market|Library|Temple|School|Hospital|Port|Palace|"
     "Road|Bridge|Garden")
WORD(job,
     "Фермер|Лесоруб|Шахтёр|Строитель|Рыбак|Ремесленник|Торговец|Исследователь|Учёный|Целитель|Страж|"
     "Правитель|Ребёнок",
     "Farmer|Logger|Miner|Builder|Fisher|Maker|Trader|Explorer|Scholar|Healer|Guard|Ruler|Child")
WORD(trait,
     "Любознательность|Трудолюбие|Лень|Общительность|Замкнутость|Смелость|Осторожность|Ум|Талант|"
     "Выносливость|Удача|Творчество",
     "Curious|Hardworking|Lazy|Outgoing|Reserved|Brave|Cautious|Clever|Talented|Hardy|Lucky|Creative")
WORD(tech,
     "Земледелие|Каменная "
     "кладка|Металлургия|Торговля|Медицина|Образование|Мореплавание|Инженерия|Магия|Транспорт",
     "Agriculture|Masonry|Metallurgy|Trade|Medicine|Education|Navigation|Engineering|Magic|Transport")
WORD(beast, "Кролик|Олень|Овца|Корова|Лиса|Волк|Медведь|Птица|Рыба|Черепаха|Лунный дух",
     "Rabbit|Deer|Sheep|Cow|Fox|Wolf|Bear|Bird|Fish|Turtle|Moon spirit")
WORD(metric,
     "Население|Люди|Эльфы|Дворфы|Орки|Государства|Поселения|Рождения|Прирост|Богатство|Животные|Температура "
     "°C|Открытия|Маршруты|Запасы|Производство|Расход",
     "Population|Humans|Elves|Dwarves|Orcs|States|Towns|Births|Growth|Wealth|Animals|Temperature "
     "°C|Discoveries|Routes|Stock|Production|Consumption")
WORD(mapName,
     "Ландшафт|Границы|Культуры|Биомы|Температура|Влажность|Плодородие|Ресурсы|Население|Богатство|Торговля|"
     "Поселения|Дипломатия|Спорные земли",
     "Landscape|Borders|Cultures|Biomes|Temperature|Moisture|Fertility|Resources|Population|Wealth|Trade|"
     "Towns|Diplomacy|Contested lands")
#undef WORD
QString Game::season() const {
    return word("Весна|Лето|Осень|Зима", "Spring|Summer|Autumn|Winter", w.season());
}
QString Game::climate() const {
    return word("Ясно|Дождь|Снег|Засуха|Ливень|Сияние|Облачно|Гроза|Метель|Туман",
                "Clear|Rain|Snow|Drought|Downpour|Aurora|Cloudy|Storm|Blizzard|Fog", w.weather);
}
QString Game::toolName(int i) const {
    if (i >= Pop && i <= Wildfire)
        return word("Бомба|Разлом|Буран|Очистка|Пожар", "Bomb|Quake|Blizzard|Restore|Fire", i - Pop);
    if (i >= Meteor && i <= Island)
        return word("Метеор|Вулкан|Потоп|Засуха|Цветение|Призма|Остров",
                    "Meteor|Volcano|Flood|Drought|Bloom|Prism|Island", i - Meteor);
    if (i >= 80)
        return beast(i - 80);
    if (i >= 60)
        return biome(i - 60);
    if (i >= 20 && i < 24)
        return race(i - 20);
    switch (i / 10) {
    case 0:
        return word("Осмотр|Земля|Вода|Глубина|Горы|Река|Поднять|Опустить|Ровнять",
                    "Inspect|Land|Water|Deep|Peak|River|Raise|Lower|Level", i);
    case 1:
        return word("Дерево|Рост|Почва|Цветы", "Tree|Grow|Soil|Flowers", i - 10);
    case 2:
        return word("Лагерь|Запасы|Знания|Улучшить|Вассал", "Camp|Supplies|Research|Upgrade|Vassal", i - 24);
    case 3:
        return word("Дождь|Снег|Облака|Тепло|Мороз|Влага|Сезон",
                    "Rain|Snow|Clouds|Heat|Frost|Moisture|Season", i - 30);
    case 4:
        return word("Дар|Лечение|Характер|Сияние", "Gift|Heal|Trait|Aurora", i - 40);
    default:
        return word("Копия|Вставка|Заливка|Пипетка", "Copy|Paste|Fill|Pick", i - 50);
    }
}
QString Game::eventText(const Event &e) const {
    if (e.kind == WarEnded)
        for (int j = int(w.wars.size()) - 1; j >= 0; j--) {
            auto &c = w.wars[j];
            if (c.end == e.day && c.a == e.town && c.b == e.arg)
                return party(j, 0) + " / " + party(j, 1) + "   ·   " + settlement(j);
        }
    if (e.kind == Damage)
        return toolName(Meteor + (e.arg & 15)) + tr2(" · погибло ", " · deaths ") +
               num((e.arg >> 4) & 32767) + tr2(" · разрушено ", " · buildings lost ") + num(e.arg >> 19);
    if (e.kind == CropLoss)
        return toolName(Meteor + (e.arg & 15)) + tr2(" · потеря продовольствия −", " · food lost −") +
               num(e.arg >> 4);
    if (e.kind == Wonder)
        return e.arg >= Meteor && e.arg <= Wildfire ? toolName(e.arg) : tr2("Чудо", "Wonder");
    QString name = e.town >= 0 ? w.towns[e.town].name : "";
    QString x =
        word("Основано поселение|Возникло королевство|Смена правителя|Открытие|Союз|Спор за "
             "земли|Договор|Нехватка пищи|Погода|Рекорд населения|Независимость|Объединение|Упадок "
             "державы|Колония|Праздник урожая|Завершено "
             "строительство|Наводнение|Извержение|Переселение|Начало войны|Конец войны",
             "Settlement founded|Kingdom formed|New ruler|Discovery|Alliance|Land dispute|Agreement|Food "
             "shortage|Weather|Population record|Independence|Union|Kingdom fell|Colony|Harvest "
             "festival|Built|Flood|Eruption|Migration|War declared|War ended",
             e.kind);
    if (e.kind == Discovery)
        x += " · " + tech(e.arg);
    if (e.kind == Monument)
        x += " · " + building(e.arg);
    if (e.kind == Record || e.kind == Crowned)
        x += " · " + num(e.arg);
    if (e.kind == Climate)
        x += " · " + word("Ясно|Дождь|Снег|Засуха|Ливень|Сияние|Облачно|Гроза|Метель|Туман",
                          "Clear|Rain|Snow|Drought|Downpour|Aurora|Cloudy|Storm|Blizzard|Fog", e.arg);
    if ((e.kind == WarStarted || e.kind == WarEnded || e.kind == Alliance || e.kind == Dispute ||
         e.kind == Treaty || e.kind == Union || e.kind == Expedition || e.kind == Resettle) &&
        e.arg >= 0 && e.arg < int(w.towns.size()))
        name += " ↔ " + w.towns[e.arg].name;
    return name.isEmpty() ? x : name + "   ·   " + x;
}
