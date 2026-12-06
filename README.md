# Flight Reservation System

## Requirements

- Windows 10 (version 1809 or later) or Windows 11 (64-bit / x64)

## Run the Portable Release

No installation or database setup is required.

1. Download and extract the release `.zip` to a writable folder (such as your Desktop or `D:\` — avoid read-only locations like `C:\Program Files`).
2. Open the extracted folder and double-click **`Flight_Reservation_System.exe`**.

On the first run, the app will automatically create a local SQLite database (`flights.db`) next to the executable and populate it with sample data. If you ever want to reset the data, just close the app and delete `flights.db`.

> **Troubleshooting:** On a fresh Windows installation, if you see an error about a missing `VCRUNTIME140.dll`, install the [Microsoft Visual C++ Redistributable (x64)](https://aka.ms/vs/17/release/vc_redist.x64.exe) and launch the app again.

## Build and Run from Source

1. Install **Visual Studio 2022** (or newer) with the **Desktop development with C++** and **Windows application development** workloads.
2. Open **`Flight Reservation System.slnx`** in Visual Studio.
3. Let Visual Studio restore NuGet packages if prompted.
4. In the top toolbar, set the configuration to **`Release`** (or **`Debug`**) and the platform to **`x64`**.
5. Press **`Ctrl + F5`** (or **`F5`** to run with the debugger) to build and launch the app.

## Demo Accounts & Test Cards

The sample database comes preloaded with three accounts you can sign in with right away:

| Role | Username | Password |
| :--- | :--- | :--- |
| Customer | `alice` | `alice123` |
| Agent | `agent` | `agent123` |
| Admin | `admin` | `admin123` |

When testing checkout, you can use these test card numbers:

- **`4111 1111 1111 1111`** — payment succeeds
- **`4000 0000 0000 0002`** — payment is declined
