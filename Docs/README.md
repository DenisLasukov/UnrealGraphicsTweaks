# Документация проекта UnrealGraphicsTweaks

Плагин для Unreal Engine 5.8:

1. Настройки diffuse lighting mode — переключение между Lambert, Oren-Nayar и Chan (2018).
2. Переключение тонмаппера — от дефолтного к AgX и другим тонамэппингам.

## Структура

- [`rfc/`](rfc/) — RFC (Request for Comments): крупные предложения по дизайну и реализации.
- [`adr/`](adr/) — ADR (Architecture Decision Records): зафиксированные архитектурные решения.

## Формат именование файлов

- RFC: `NNNN-kratkoe-nazvanie.md` (например, `0001-diffuse-lighting-modes.md`)
- ADR: `NNNN-kratkoe-nazvanie.md` (например, `0001-sozdanie-cherez-plugin.md`)

Номера идут последовательно внутри каждой папки.