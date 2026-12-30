# RFC (Request for Comments)

Здесь хранятся предложения по дизайну и реализации функционала плагина.

## Процесс

1. Автор создаёт файл `NNNN-nazvanie.md` (следующий свободный номер).
2. RFC обсуждается и проходит ревью.
3. После одобрения статус меняется на `Accepted`; отклонённые — на `Rejected`.
4. Если решение затрагивает архитектуру — по итогам фиксируется отдельный ADR в `../adr/`.

## Шаблон RFC

```markdown
# RFC NNNN: <краткое название>

- Статус: Draft | In Review | Accepted | Rejected
- Дата: YYYY-MM-DD

## Motivation (зачем это нужно)

## Detailed design (как это будет работать)

## Alternatives considered (рассмотренные альтернативы)

## Unresolved questions (открытые вопросы)
```