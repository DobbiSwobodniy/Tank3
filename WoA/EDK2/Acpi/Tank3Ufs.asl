/*
 * Tank3 UFS ACPI resource template.
 *
 * CI also compiles this ASL into an AML validation artifact; EDK2 build uses a safe setup shell.
 * DEVELOPMENT ONLY: _STA returns 0 so Windows will not enumerate this device.
 * Do not change _STA to 0x0F or integrate this SSDT until the Android 16 DTB,
 * firmware GIC tables, UEFI handoff, power/clock state and DMA contract are
 * independently verified.
 *
 * UFS resource source: pinned Tank3 MT6895 DTS, commit
 * 7c10c226b39e45b7fb1d81e9552037caaa999e99.
 */

DefinitionBlock ("", "SSDT", 2, "TANK3", "UFS0ACPI", 0x00000001)
{
    Scope (\_SB)
    {
        Device (UFS0)
        {
            Name (_HID, "MTKU0001")
            Name (_UID, Zero)

            // Disabled until the platform handoff is proven.
            Method (_STA, 0, NotSerialized)
            {
                Return (Zero)
            }

            Name (_CRS, ResourceTemplate ()
            {
                Memory32Fixed (ReadWrite, 0x112B0000, 0x00002300)

                // Tank3 DTS: GIC_SPI 137, level-high => GSIV 169.
                // Re-check the target firmware's ACPI GIC routing before use.
                Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, , , )
                {
                    169
                }
            })
        }
    }
}
