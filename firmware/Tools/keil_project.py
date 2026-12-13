"""Generate MDK-ARM/chen_bot_v1_5_0es.uvprojx for the V1.5.0ES bench project.

Group layout follows the vendor convention (Application/..., Drivers/...,
Middlewares/...) so the tree reads like a normal Keil workspace. The template and
the vendor libraries both live inside this project, so the workspace can be
regenerated and rebuilt from a fresh clone.
"""
import re
import xml.etree.ElementTree as ET
from pathlib import Path

DEV = Path(__file__).resolve().parents[1]        # firmware/
TEMPLATE = DEV / "Tools/template/mc02_lcd_smoke.uvprojx"
OUT = DEV / "MDK-ARM/chen_bot_v1_5_0es.uvprojx"
VENDOR = DEV / "Vendor"

GROUPS = [
    ("Application/User/APP", ["Firmware/main.c", "Firmware/APP/app.c"], 1),
    ("Application/User/HMI", ["Firmware/HMI/hmi.c"], 1),
    ("Application/User/Control", [
        "Firmware/Control/chassis.c",
        "Firmware/Control/pid.c",
        "Firmware/Control/safety.c",
        "Firmware/Control/servo_ctrl.c",
        "Firmware/Control/speed_loop.c",
    ], 1),
    ("Application/User/Service", [
        "Firmware/Service/faults.c",
        "Firmware/Service/param_store.c",
        "Firmware/Service/product.c",
        "Firmware/Service/protocol.c",
        "Firmware/Service/snapshot.c",
    ], 1),
    ("Application/User/Debug", ["Firmware/Debug/debug_service.c"], 1),
    ("Application/User/Config", ["Firmware/Config/params.c"], 1),
    ("Drivers/BSP", [
        "Firmware/BSP/board.c",
        "Firmware/BSP/imu.c",
        "Firmware/BSP/lcd.c",
        "Firmware/BSP/uart_link.c",
        "Firmware/BSP/timebase.c",
    ], 1),
    ("Drivers/Devices", [
        "Firmware/Device/keys.c",
        "Firmware/Device/Real/real_devices.c",
    ], 1),
    ("Drivers/Devices/Mock", ["Firmware/Device/Mock/mock.c"], 1),
]

HAL = ["", "_cortex", "_rcc", "_rcc_ex", "_flash", "_flash_ex", "_pwr", "_pwr_ex",
       "_gpio", "_tim", "_tim_ex", "_uart", "_uart_ex", "_dma", "_dma_ex",
       "_adc", "_adc_ex", "_spi", "_spi_ex"]

INCLUDES = [
    "config",
    "..\\Firmware\\Config", "..\\Firmware\\BSP", "..\\Firmware\\Device",
    "..\\Firmware\\Device\\Real", "..\\Firmware\\Device\\Mock", "..\\Firmware\\Control",
    "..\\Firmware\\Service", "..\\Firmware\\Debug", "..\\Firmware\\APP", "..\\Firmware\\HMI",
    "..\\Vendor\\STM32H7xx_HAL_Driver\\Inc",
    "..\\Vendor\\CMSIS\\Include",
    "..\\Vendor\\CMSIS\\Device\\Include",
    "..\\Vendor\\FreeRTOS\\Source\\include",
    "..\\Vendor\\FreeRTOS\\Source\\portable\\RVDS\\ARM_CM4F",
]

DEFINES = ("STM32H723xx,USE_HAL_DRIVER,HSE_VALUE=24000000UL,CHEN_PROFILE=2,"
           "CHEN_FW_VERSION_STR=\"1.5.0\"")

MODULES = ["HAL_UART_MODULE_ENABLED", "HAL_ADC_MODULE_ENABLED", "HAL_SPI_MODULE_ENABLED",
           "HAL_TIM_MODULE_ENABLED", "HAL_DMA_MODULE_ENABLED", "HAL_GPIO_MODULE_ENABLED",
           "HAL_PWR_MODULE_ENABLED", "HAL_FLASH_MODULE_ENABLED"]


def vendor(rel):
    return "..\\Vendor\\" + rel.replace("/", "\\")


def local(rel):
    return "..\\" + rel.replace("/", "\\")


def write_hal_conf():
    """The vendor conf leaves UART/ADC disabled; uVision has no patch step."""
    source = (VENDOR / "config/stm32h7xx_hal_conf.h").read_text()
    for module in MODULES:
        if not re.search(rf"^\s*#define\s+{module}\b", source, re.M):
            source = source.replace("#define HAL_MODULE_ENABLED",
                                    f"#define HAL_MODULE_ENABLED\n#define {module}", 1)
    target = DEV / "MDK-ARM/config/stm32h7xx_hal_conf.h"
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_text(source)


def add_group(groups, name, entries):
    group = ET.SubElement(groups, "Group")
    ET.SubElement(group, "GroupName").text = name
    files = ET.SubElement(group, "Files")
    for path, file_type in entries:
        f = ET.SubElement(files, "File")
        ET.SubElement(f, "FileName").text = Path(path.replace("\\", "/")).name
        ET.SubElement(f, "FileType").text = str(file_type)
        ET.SubElement(f, "FilePath").text = path


def main():
    write_hal_conf()

    tree = ET.parse(TEMPLATE)
    root = tree.getroot()
    target = root.find("./Targets/Target")
    target.find("TargetName").text = "CHEN_BOT_ES"
    tco = target.find("./TargetOption/TargetCommonOption")
    tco.find("OutputName").text = "chen_bot_v1_5_0es"
    tco.find("OutputDirectory").text = "..\\..\\build\\keil\\chen_bot_v1_5_0es\\"
    tco.find("ListingPath").text = "..\\..\\build\\keil\\chen_bot_v1_5_0es\\"

    ads = target.find("./TargetOption/TargetArmAds")
    vc = ads.find("./Cads/VariousControls")
    vc.find("Define").text = DEFINES
    vc.find("IncludePath").text = ";".join(INCLUDES)
    ads.find("./LDads/ScatterFile").text = "..\\Firmware\\BSP\\layout.sct"

    groups = target.find("Groups")
    for child in list(groups):
        groups.remove(child)

    for name, entries, file_type in GROUPS:
        add_group(groups, name, [(local(p), file_type) for p in entries])

    add_group(groups, "Application/MDK-ARM", [(vendor("startup/startup_stm32h723xx.s"), 2)])
    add_group(groups, "Drivers/CMSIS", [(vendor("CMSIS/Device/system_stm32h7xx.c"), 1)])
    add_group(groups, "Drivers/STM32H7xx_HAL_Driver",
              [(vendor(f"STM32H7xx_HAL_Driver/Src/stm32h7xx_hal{n}.c"), 1) for n in HAL])
    add_group(groups, "Middlewares/FreeRTOS", [
        (vendor("FreeRTOS/Source/tasks.c"), 1),
        (vendor("FreeRTOS/Source/queue.c"), 1),
        (vendor("FreeRTOS/Source/list.c"), 1),
        (vendor("FreeRTOS/Source/portable/RVDS/ARM_CM4F/port.c"), 1),
    ])

    OUT.parent.mkdir(parents=True, exist_ok=True)
    tree.write(OUT, encoding="UTF-8", xml_declaration=True)
    print(f"wrote {OUT} with {len(groups)} groups")


if __name__ == "__main__":
    main()
