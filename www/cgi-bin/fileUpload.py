#!/usr/bin/env python3

import os
import cgi
import cgitb
import uuid
import re
import traceback
import sys

def print_html_response(body, debug_log=""):
    sys.stdout.write("Content-Type: text/html\r\n\r\n");
    sys.stdout.write("<html><body>")
    sys.stdout.write(body)
    if debug_log:
        print("<hr><h4>CGI Log:</h4><pre>")
        print(debug_log)
        print("</pre>")
    print("</body></html>")

def check_write(path):
    return (os.access(path, os.W_OK))

def debugger(msg):
    debug_log.append(msg)

debug_log = []

try:
    method = os.environ.get("REQUEST_METHOD", "GET").upper()
    debugger(f"Method: {method}")
    
    if method == "GET":
        name = cgi.FieldStorage().getfirst("name", "John Doe")
        print_html_response(f"<h2>Hey, {name}!</h2>", "\n".join(debug_log))
        sys.exit(0)
        
    BASE_DIR = os.getcwd()
    UPLOAD_DIR = os.path.join(BASE_DIR, "www", "uploads")
    MAX_FILE_SIZE = 5 * 1024 * 1024  # 5MB
    ALLOWED_EXTENSIONS = {'.jpeg', '.jpg', '.pdf', '.png', '.txt'}
    
    debugger(f"UPLOAD_DIR: {UPLOAD_DIR}")
    if not UPLOAD_DIR.startswith(BASE_DIR):
            raise Exception("Error: Invalid upload path.")

    os.makedirs(UPLOAD_DIR, exist_ok=True)
    
    if not check_write(UPLOAD_DIR):
        raise Exception(f"Error: No write permission to {UPLOAD_DIR}.")

    form = cgi.FieldStorage()

    if "file" not in form:
        raise Exception("Error: Missing 'file' field.")

    fileitem = form["file"]
    
    if not fileitem.filename or not hasattr(fileitem, 'file'):
        raise Exception("Error: No file / Invalid file selected.")

    file_content = fileitem.file.read()
    file_size = len(file_content)
    debugger(f"File size: {file_size} bytes")

    if file_size > MAX_FILE_SIZE:
        raise Exception(f"Error: File too large.")
        
    name_cleaned = re.sub(r'[^a-zA-Z0-9_.-]', '_', os.path.basename(fileitem.filename))
    ext = os.path.splitext(name_cleaned)[1].lower()
    debugger(f"Sanitised filename: {name_cleaned}")

    if ext not in ALLOWED_EXTENSIONS:
        raise Exception(f"Error: File type {ext} is invalid.")

    unique_name = f"{uuid.uuid4().hex}{ext}"
    save_path = os.path.join(UPLOAD_DIR, unique_name)
    debugger(f"File saved to: {save_path}")

    with open(save_path, 'wb') as f:
            f.write(file_content)

    print_html_response(f"</p>File uploaded successfully as: <b>{unique_name}</b></p>", "\n".join(debug_log))

except Exception as e:
    debugger(str(e))
    print_html_response("<h3>Upload Failed</h3>", "\n".join(debug_log))
