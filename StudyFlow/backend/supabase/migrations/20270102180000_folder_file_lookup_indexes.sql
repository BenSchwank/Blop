-- Faster folder/file listing and deletes for Blop Study.
-- Safe to run repeatedly.

create index if not exists folders_username_idx
  on public.folders (username);

create index if not exists folders_username_parent_idx
  on public.folders (username, parent_id);

create index if not exists files_username_idx
  on public.files (username);

create index if not exists files_username_folder_idx
  on public.files (username, folder_id);
