module AtelierBodyCompat.Config

import AtelierBodyCompat.Types.*

public class AtelierBodyCompatConfig {

  public static func Get() -> ref<AtelierBodyCompatConfig> {
    let instance: ref<AtelierBodyCompatConfig> = new AtelierBodyCompatConfig();
    return instance;
  }

  @runtimeProperty("ModSettings.mod", "Atelier Body Compat")
  @runtimeProperty("ModSettings.category", "General")
  @runtimeProperty("ModSettings.category.order", "1")
  @runtimeProperty("ModSettings.displayName", "Enable Compatibility Indicators")
  @runtimeProperty("ModSettings.description", "Show body compatibility badges and tooltip info in Virtual Atelier stores.")
  public let enabled: Bool = true;

  @runtimeProperty("ModSettings.mod", "Atelier Body Compat")
  @runtimeProperty("ModSettings.category", "General")
  @runtimeProperty("ModSettings.category.order", "1")
  @runtimeProperty("ModSettings.displayName", "Active Body Mod")
  @runtimeProperty("ModSettings.description", "Auto-detect installed body mod from archive/pc/mod/ or override manually.")
  @runtimeProperty("ModSettings.displayValues.Auto", "Auto-Detect")
  @runtimeProperty("ModSettings.displayValues.Vanilla", "Vanilla / VTK")
  @runtimeProperty("ModSettings.displayValues.EBB", "Hyst EBB")
  @runtimeProperty("ModSettings.displayValues.EBBP", "Hyst EBBP")
  @runtimeProperty("ModSettings.displayValues.EBBRB", "Hyst EBBRB")
  @runtimeProperty("ModSettings.displayValues.EBBPRB", "Hyst EBBPRB")
  @runtimeProperty("ModSettings.displayValues.RB", "Hyst RB")
  @runtimeProperty("ModSettings.displayValues.Angel", "Hyst Angel")
  @runtimeProperty("ModSettings.displayValues.Lush", "Lush")
  @runtimeProperty("ModSettings.displayValues.Solo", "Solo")
  @runtimeProperty("ModSettings.displayValues.EVE", "EVE")
  @runtimeProperty("ModSettings.displayValues.Flat", "Flat")
  @runtimeProperty("ModSettings.displayValues.Gymfiend", "Gymfiend")
  @runtimeProperty("ModSettings.displayValues.Adonis", "Adonis")
  @runtimeProperty("ModSettings.displayValues.Atlas", "Atlas")
  public let activeBodyOverride: BodyCompatBodyOption = BodyCompatBodyOption.Auto;

  @runtimeProperty("ModSettings.mod", "Atelier Body Compat")
  @runtimeProperty("ModSettings.category", "Display")
  @runtimeProperty("ModSettings.category.order", "2")
  @runtimeProperty("ModSettings.displayName", "Show Unknown Badges")
  @runtimeProperty("ModSettings.description", "Display a yellow/gray '?' badge on items with no detectable body metadata.")
  public let showUnknownBadges: Bool = true;

  @runtimeProperty("ModSettings.mod", "Atelier Body Compat")
  @runtimeProperty("ModSettings.category", "Display")
  @runtimeProperty("ModSettings.category.order", "2")
  @runtimeProperty("ModSettings.displayName", "Show Toggleable Feet Warnings")
  @runtimeProperty("ModSettings.description", "Flag heels/TF footwear items when Toggleable Feet support is not detected.")
  public let showTfWarnings: Bool = true;

  @runtimeProperty("ModSettings.mod", "Atelier Body Compat")
  @runtimeProperty("ModSettings.category", "Display")
  @runtimeProperty("ModSettings.category.order", "2")
  @runtimeProperty("ModSettings.displayName", "Universal Slots as Compatible")
  @runtimeProperty("ModSettings.description", "Treat non-body-fitted slots (Head, Face, Glasses, Weapons) as Compatible.")
  public let treatUniversalAsCompatible: Bool = true;

  @runtimeProperty("ModSettings.mod", "Atelier Body Compat")
  @runtimeProperty("ModSettings.category", "Store Filter")
  @runtimeProperty("ModSettings.category.order", "3")
  @runtimeProperty("ModSettings.displayName", "Default Store Filter")
  @runtimeProperty("ModSettings.description", "Initial body compatibility filter when opening a Virtual Atelier store.")
  @runtimeProperty("ModSettings.displayValues.All", "Show All")
  @runtimeProperty("ModSettings.displayValues.CompatibleOnly", "Compatible Only")
  @runtimeProperty("ModSettings.displayValues.HideIncompatible", "Hide Incompatible")
  public let defaultStoreFilter: BodyCompatFilterMode = BodyCompatFilterMode.All;
}
