"""
PlatformIO pre-build script: quiet_ble.py

Compiles two files of the framework's BLE library without their log output.
BLEClient prints every failed connect as "status=133 Unknown ESP_ERR error" and
BLERemoteCharacteristic prints a harmless descriptor error on every connect.
m25_ble.cpp reports both the failure and its reason itself.
"""

Import("env")  # type: ignore # noqa: F821


def _without_logs(env, node):
    return env.Object(node, CCFLAGS=env["CCFLAGS"] + ["-DCORE_DEBUG_LEVEL=0"])


for _pattern in ("*BLEClient.cpp", "*BLERemoteCharacteristic.cpp"):
    env.AddBuildMiddleware(_without_logs, _pattern)  # type: ignore # noqa: F821
