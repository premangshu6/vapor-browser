import os
import urllib.request
import tarfile
import subprocess
import sys
import ssl

# A stable CEF build for Windows 64-bit (from Spotify automated builds)
CEF_URL = "https://cef-builds.spotifycdn.com/cef_binary_146.0.12%2Bg6214c8e%2Bchromium-146.0.7680.179_windows64.tar.bz2"
CEF_ARCHIVE = "cef_binary.tar.bz2"
CEF_DIR = "cef"

def download_cef():
    if not os.path.exists(CEF_ARCHIVE):
        print(f"Downloading CEF from {CEF_URL}...")
        print("This will take a while, it is ~160MB...")
        context = ssl._create_unverified_context()
        with urllib.request.urlopen(CEF_URL, context=context) as response, open(CEF_ARCHIVE, 'wb') as out_file:
            out_file.write(response.read())
        print("Download complete.")
    else:
        print("CEF archive already exists.")

def extract_cef():
    if not os.path.exists(CEF_DIR):
        print("Extracting CEF...")
        with tarfile.open(CEF_ARCHIVE, "r:bz2") as tar:
            tar.extractall()
        # Rename the extracted folder to 'cef'
        extracted_folders = [f for f in os.listdir() if f.startswith("cef_binary_") and os.path.isdir(f)]
        if extracted_folders:
            os.rename(extracted_folders[0], CEF_DIR)
            print("Extraction complete.")
        else:
            raise Exception("Failed to find extracted CEF directory.")
    else:
        print("CEF directory already exists.")

def build_project():
    print("Building project with CMake...")
    os.makedirs("build", exist_ok=True)
    os.chdir("build")
    
    # Configure project
    print("Configuring CMake...")
    subprocess.check_call(["cmake", ".."])
    
    # Build project
    print("Building executable (this compiles libcef_dll_wrapper and our source)...")
    subprocess.check_call(["cmake", "--build", ".", "--config", "Release"])
    
    print("\n========================================")
    print("Build complete! Executable is located at:")
    print(os.path.abspath(os.path.join("Release", "SecureBrowser.exe")))
    print("========================================")

if __name__ == "__main__":
    try:
        download_cef()
        extract_cef()
        build_project()
    except Exception as e:
        print(f"Error during setup: {e}")
        sys.exit(1)
