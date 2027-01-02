import os
import sys
import time
import unittest

sys.path.insert(0, os.path.dirname(os.path.dirname(__file__)))
sys.path.insert(0, os.path.dirname(__file__))

from data_manager import DataManager
from fake_supabase import FakeSupabase


class FolderFileMutationTests(unittest.TestCase):
    def setUp(self):
        self.db = FakeSupabase()
        DataManager._supabase = self.db
        DataManager._supabase_signing = self.db
        self.db.tables["folders"] = [
            {"id": "root", "username": "u", "name": "Root", "parent_id": None, "created_at": "2026-01-01"},
            {"id": "child", "username": "u", "name": "Child", "parent_id": "root", "created_at": "2026-01-02"},
        ]
        self.db.tables["files"] = [
            {
                "id": "pdf1",
                "username": "u",
                "folder_id": "child",
                "name": "Skript.pdf",
                "type": "pdf",
                "file_url": "u/child/skript.pdf",
                "archived": False,
            },
            {
                "id": "note1",
                "username": "u",
                "folder_id": "root",
                "name": "Notiz",
                "type": "summary",
                "content": "hi",
                "archived": False,
            },
        ]

    def test_delete_file_removes_row_and_returns_false_when_missing(self):
        self.assertTrue(DataManager.delete_file("u", "root", "note1"))
        ids = {row["id"] for row in self.db.tables["files"]}
        self.assertNotIn("note1", ids)
        self.assertFalse(DataManager.delete_file("u", "root", "note1"))

    def test_delete_folder_removes_descendants_and_files(self):
        self.assertTrue(DataManager.delete_folder("root", "u"))
        self.assertEqual(self.db.tables["folders"], [])
        self.assertEqual(self.db.tables["files"], [])
        deadline = time.time() + 1
        while time.time() < deadline and "u/child/skript.pdf" not in self.db.storage_removed:
            time.sleep(0.02)
        self.assertIn("u/child/skript.pdf", self.db.storage_removed)

    def test_delete_missing_folder_returns_false(self):
        self.assertFalse(DataManager.delete_folder("missing", "u"))

    def test_save_transcript_returns_created_row(self):
        created = DataManager.save_transcript("Neues Dokument", "", "u", "root", file_type="summary")
        self.assertTrue(created["id"].startswith("transcript_"))
        self.assertEqual(created["type"], "summary")
        self.assertEqual(created["content"], "")

    def test_archive_and_unarchive_file(self):
        self.assertTrue(DataManager.set_file_archived("u", "root", "note1", True))
        listed = DataManager.list_files("u", "root")
        note = next(f for f in listed if f["id"] == "note1")
        self.assertTrue(note["archived"])
        self.assertTrue(DataManager.set_file_archived("u", "root", "note1", False))
        listed = DataManager.list_files("u", "root")
        note = next(f for f in listed if f["id"] == "note1")
        self.assertFalse(note["archived"])

    def test_unarchive_treats_string_false_as_restored(self):
        self.db.tables["files"][1]["archived"] = "false"
        listed = DataManager.list_files("u", "root")
        note = next(f for f in listed if f["id"] == "note1")
        self.assertFalse(note["archived"])
        self.db.tables["files"][1]["archived"] = "true"
        listed = DataManager.list_files("u", "root")
        note = next(f for f in listed if f["id"] == "note1")
        self.assertTrue(note["archived"])
        self.assertTrue(DataManager.set_file_archived("u", "root", "note1", False))
        listed = DataManager.list_files("u", "root")
        note = next(f for f in listed if f["id"] == "note1")
        self.assertFalse(note["archived"])

    def test_list_subfolders_counts_only_child_files(self):
        rows = DataManager.list_subfolders("u", "root")
        self.assertEqual(len(rows), 1)
        self.assertEqual(rows[0]["id"], "child")
        self.assertEqual(rows[0]["file_count"], 1)


if __name__ == "__main__":
    unittest.main()
