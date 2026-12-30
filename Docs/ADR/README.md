# ADR (Architecture Decision Records)

Здесь хранятся зафиксированные архитектурные решения проекта.

## Процесс

1. Решение фиксируется в файле `NNNN-nazvanie.md` (следующий свободный номер).
2. ADR не изменяется после принятия — если решение меняется, создаётся новый ADR,
   а старый помечается как `Superseded by ADR NNNN`.
3. Статусы: `Proposed` | `Accepted` | `Deprecated` | `Superseded`.

## Шаблон ADR

```markdown
# ADR NNNN: <краткое название решения>

- Статус: Proposed | Accepted | ...
- Дата: YYYY-MM-DD

## Context (какая задача / ограничение)

## Decision (что решили сделать)

## Consequences (последствия: плюсы, минусы, риски)
```