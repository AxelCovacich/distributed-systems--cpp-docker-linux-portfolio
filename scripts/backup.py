import os
import shutil
import datetime
import gzip
import sqlite3  


DB_PATH = "../var/lib/my_db.sqlite3"
LOG_DIR = "../var/logs"
BACKUP_DIR = "../backup"

def ensure_backup_dir():
    if not os.path.exists(BACKUP_DIR):
        os.makedirs(BACKUP_DIR, mode=0o755) # Create with rwxr-xr-x permissions

def backup_file(src_path, prefix, compress=False):
    if not os.path.exists(src_path):
        print(f"File not found: {src_path}")
        return
        
    date_str = datetime.datetime.now().strftime("%Y%m%d_%H%M%S")    # Format: YYYYMMDD_HHMMSS
    base_name = f"{prefix}_{date_str}.db"                              # e.g., db_backup_20231005_153000
    dest_path = os.path.join(BACKUP_DIR, base_name)     

    # sqlite3 API for backup
    src_con = sqlite3.connect(src_path, isolation_level=None)  # connect to source DB
    dest_con = sqlite3.connect(dest_path)                       # connect to destination DB

    try:
        
        # Use the backup API to copy the database efficiently
        with dest_con:
            src_con.backup(dest_con, pages=0, progress=None)  # pages=0 means copy all pages
        print(f"Backup created: {dest_path}")

        if compress:
            gz_path = dest_path + ".gz"
            with open(dest_path, "rb") as f_in, gzip.open(gz_path, "wb") as f_out:
                shutil.copyfileobj(f_in, f_out)
            os.remove(dest_path)
            print(f"Backup compressed: {gz_path}")

    finally:
        try:
            dest_con.close()
        except Exception:
            pass
        try:
            src_con.close()
        except Exception:
            pass

def backup_all_logs():
    for fname in os.listdir(LOG_DIR):
        if fname.endswith(".gz"):               # Only copy compressed logs will be backed up
            date_str = datetime.datetime.now().strftime("%Y%m%d_%H%M%S")
            src = os.path.join(LOG_DIR, fname)
            dest = os.path.join(BACKUP_DIR, f"{date_str}_{fname}")
            shutil.copy2(src, dest)
            print(f"Copied log: {fname}")

def main():
    ensure_backup_dir()
    backup_file(DB_PATH, "db_backup", compress=True)
    backup_all_logs()

if __name__ == "__main__":
    main()


"""
Automatic Backup Setup (for administrator):

To have this script run automatically every week, the administrator should:

1. Open the system's scheduled tasks file (crontab):
   $ crontab -e

2. Add the following line at the end of the file to execute the backup every Monday at 3 AM:
   0 3 * * 1 python3 path/to/backup.py (if you run the server locally on host)
   0 3 * * 1 docker exec galileo-server python3 /Last_of_Us_System/scripts/backup.py (if you run the server in a Docker container)

   - The first number (0) is the minute.
   - The second (3) is the hour (3 AM).
   - The third (*) is the day of the month (any day).
   - The fourth (*) is the month (any month).
   - The fifth (1) is the day of the week (1 = Monday).

3. Save and exit the editor.

This ensures the backup runs automatically every week without manual intervention.
"""