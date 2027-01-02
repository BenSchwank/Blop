"""Minimal in-memory Supabase stand-in for StudyFlow unit tests."""
from __future__ import annotations

import copy
from typing import Dict, List


class Result:
    def __init__(self, data):
        self.data = data


class Query:
    def __init__(self, store: "FakeSupabase", table: str):
        self.store = store
        self.table = table
        self._filters = []
        self._in_filters = []
        self._select = "*"
        self._op = "select"
        self._payload = None
        self._order = None
        self._limit = None

    def select(self, columns="*", count=None):
        self._op = "select"
        self._select = columns
        return self

    def insert(self, payload):
        self._op = "insert"
        self._payload = payload
        return self

    def upsert(self, payload):
        self._op = "upsert"
        self._payload = payload
        return self

    def update(self, payload):
        self._op = "update"
        self._payload = payload
        return self

    def delete(self):
        self._op = "delete"
        return self

    def eq(self, key, value):
        self._filters.append((key, value))
        return self

    def neq(self, key, value):
        self._filters.append((key, ("__neq__", value)))
        return self

    def in_(self, key, values):
        self._in_filters.append((key, list(values)))
        return self

    def order(self, key, desc=False):
        self._order = (key, desc)
        return self

    def limit(self, n):
        self._limit = n
        return self

    def _match(self, row: dict) -> bool:
        for key, value in self._filters:
            if isinstance(value, tuple) and value and value[0] == "__neq__":
                if row.get(key) == value[1]:
                    return False
                continue
            if row.get(key) != value:
                return False
        for key, values in self._in_filters:
            if row.get(key) not in values:
                return False
        return True

    def execute(self):
        self.store.query_count += 1
        rows = self.store.tables.setdefault(self.table, [])
        if self._op == "select":
            matched = [r for r in rows if self._match(r)]
            if self._order:
                key, desc = self._order
                matched.sort(key=lambda r: r.get(key) or "", reverse=desc)
            if self._limit is not None:
                matched = matched[: self._limit]
            if self._select and self._select != "*":
                cols = [c.strip() for c in str(self._select).split(",") if c.strip()]
                matched = [{c: r.get(c) for c in cols} for r in matched]
            return Result(copy.deepcopy(matched))
        if self._op == "insert":
            payloads = self._payload if isinstance(self._payload, list) else [self._payload]
            inserted = []
            for payload in payloads:
                row = copy.deepcopy(payload)
                rows.append(row)
                inserted.append(copy.deepcopy(row))
            return Result(inserted)
        if self._op == "upsert":
            payloads = self._payload if isinstance(self._payload, list) else [self._payload]
            out = []
            for payload in payloads:
                row = copy.deepcopy(payload)
                pk = "id" if "id" in row else "username"
                found = next((i for i, existing in enumerate(rows) if existing.get(pk) == row.get(pk)), None)
                if found is None:
                    rows.append(row)
                else:
                    rows[found].update(row)
                    row = rows[found]
                out.append(copy.deepcopy(row))
            return Result(out)
        if self._op == "update":
            updated = []
            for row in rows:
                if self._match(row):
                    row.update(copy.deepcopy(self._payload or {}))
                    updated.append(copy.deepcopy(row))
            return Result(updated)
        if self._op == "delete":
            keep, deleted = [], []
            for row in rows:
                (deleted if self._match(row) else keep).append(row)
            self.store.tables[self.table] = keep
            return Result(copy.deepcopy(deleted))
        return Result([])


class StorageBucket:
    def __init__(self, store: "FakeSupabase"):
        self.store = store

    def remove(self, paths):
        self.store.storage_removed.extend(list(paths or []))
        return {"ok": True}


class Storage:
    def __init__(self, store: "FakeSupabase"):
        self.store = store

    def from_(self, bucket):
        return StorageBucket(self.store)


class FakeSupabase:
    def __init__(self):
        self.tables: Dict[str, List[dict]] = {}
        self.query_count = 0
        self.storage_removed: List[str] = []
        self.storage = Storage(self)

    def table(self, name: str) -> Query:
        return Query(self, name)
