"""PlatformIO pre-script: let one environment build its LittleFS image from a
different folder.

PlatformIO's data_dir is a project-wide setting. An environment that sets
custom_data_dir in platformio.ini gets that folder instead.
"""

from pathlib import Path

Import("env")  # noqa: F821

data_dir = env.GetProjectOption("custom_data_dir", "")  # noqa: F821
if data_dir:
    env.Replace(PROJECT_DATA_DIR=str(Path(env.subst("$PROJECT_DIR")) / data_dir))  # noqa: F821
