import os
import sys
import shutil
import subprocess


def compress_file(src_file, dest_dir):
    filename = os.path.basename(src_file)
    dest_file = os.path.join(dest_dir, f"{filename}.zst")
    log_file = os.path.join(dest_dir, f"zstd.log")

    os.makedirs(dest_dir, exist_ok=True)

    if os.path.exists(dest_file) and os.path.getsize(dest_file) > 0:
        print(f"Compressed file already exists - Skipping - Filename: {filename}")
        return

    cmd = [
        "zstd",
        "-9",
        "-T0",
        "-f",
        src_file,
        "-o",
        dest_file,
    ]

    print(f"Compressing - Src File: {src_file}, Dest File: {dest_file}")

    with open(log_file, "w") as log:
        result = subprocess.run(cmd, stdout=log, stderr=log)

    if result.returncode != 0:
        print(f"Compression failed - Filename: {filename}")
        if os.path.exists(dest_file) and os.path.getsize(dest_file) == 0:
            os.remove(dest_file)
        return

    if not os.path.exists(dest_file) or os.path.getsize(dest_file) == 0:
        print(f"Compression reported success but output missing/empty - Filename: {filename}")
        return

    print(f"Compression completed - Filename: {filename}")


def copy_file(filepath, dest_dir):
    filename = os.path.basename(filepath)
    dest_file_path = os.path.join(dest_dir, filename)

    if os.path.exists(dest_file_path):
        print(f"File already exists - Skipping - Filename: {filename}")
        return

    os.makedirs(dest_dir, exist_ok=True)

    print(f"Copying - Src File: {filename}, Dest Dir: {dest_dir}")
    shutil.copy2(filepath, dest_file_path)


def compress_directory(src_dir, dest_dir):
    dirname = os.path.basename(os.path.normpath(src_dir))
    print(f"Processing directory - Src Dir: {src_dir}, Dest Dir: {dest_dir}, Name: {dirname}")

    for entry in os.listdir(src_dir):
        src_path = os.path.join(src_dir, entry)
        if os.path.isdir(src_path):
            # recurse into nested directories, preserving structure
            compress_directory(src_path, os.path.join(dest_dir, entry))
        else:
            compress_file(src_path, dest_dir)


def compress_data(src_dir, output_dir):
    print(f"Compress Data - Src Dir: {src_dir}, Output Dir: {output_dir}")

    for date in os.listdir(src_dir):
        if len(date) != 8:
            print(f"Ignoring {date}")
            continue

        date_dir = os.path.join(src_dir, date)
        if not os.path.isdir(date_dir):
            print(f"Ignoring non-directory {date_dir}")
            continue

        dest_dir = os.path.join(output_dir, date)

        for filename in os.listdir(date_dir):
            path = os.path.join(date_dir, filename)
            if os.path.isdir(path):
                compress_directory(path, os.path.join(dest_dir, filename))
            else:
                copy_file(path, dest_dir)


if __name__ == '__main__':
    if len(sys.argv) != 3:
        print(f"Usage: {sys.argv[0]} <src_dir> <output_dir>")
        sys.exit(1)

    SRC = sys.argv[1]
    OUTPUT_DIR = sys.argv[2]

    compress_data(SRC, OUTPUT_DIR)