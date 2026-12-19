module AtelierBodyCompat.Types

public enum BodyCompatStatus {
  Unknown = 0,
  Compatible = 1,
  Incompatible = 2
}

public enum BodyCompatTfStatus {
  None = 0,
  Compatible = 1,
  Warning = 2,
  Unknown = 3
}

public enum BodyCompatFilterMode {
  All = 0,
  CompatibleOnly = 1,
  HideIncompatible = 2
}

public enum BodyCompatBodyOption {
  Auto = 0,
  Vanilla = 1,
  EBB = 2,
  EBBP = 3,
  EBBRB = 4,
  EBBPRB = 5,
  RB = 6,
  Angel = 7,
  Lush = 8,
  Solo = 9,
  EVE = 10,
  Flat = 11,
  Gymfiend = 12,
  Adonis = 13,
  Atlas = 14
}

public struct BodyCompatResult {
  public let status: BodyCompatStatus;
  public let confidence: Int32;
  public let tfStatus: BodyCompatTfStatus;
  public let isUniversal: Bool;
  public let supportedBodies: String;
  public let reason: String;
}

public class BodyCompatHelpers {
  public static func BodyOptionToCName(option: BodyCompatBodyOption) -> CName {
    switch option {
      case BodyCompatBodyOption.Auto: return n"auto";
      case BodyCompatBodyOption.Vanilla: return n"vanilla";
      case BodyCompatBodyOption.EBB: return n"ebb";
      case BodyCompatBodyOption.EBBP: return n"ebbp";
      case BodyCompatBodyOption.EBBRB: return n"ebbrb";
      case BodyCompatBodyOption.EBBPRB: return n"ebbprb";
      case BodyCompatBodyOption.RB: return n"rb";
      case BodyCompatBodyOption.Angel: return n"angel";
      case BodyCompatBodyOption.Lush: return n"lush";
      case BodyCompatBodyOption.Solo: return n"solo";
      case BodyCompatBodyOption.EVE: return n"eve";
      case BodyCompatBodyOption.Flat: return n"flat";
      case BodyCompatBodyOption.Gymfiend: return n"gymfiend";
      case BodyCompatBodyOption.Adonis: return n"adonis";
      case BodyCompatBodyOption.Atlas: return n"atlas";
    };
    return n"auto";
  }

  public static func FilterModeLabel(mode: BodyCompatFilterMode) -> String {
    switch mode {
      case BodyCompatFilterMode.All: return "BODY: ALL";
      case BodyCompatFilterMode.CompatibleOnly: return "BODY: COMPAT";
      case BodyCompatFilterMode.HideIncompatible: return "BODY: HIDE INCOMPAT";
    };
    return "BODY: ALL";
  }

  public static func NextFilterMode(mode: BodyCompatFilterMode) -> BodyCompatFilterMode {
    switch mode {
      case BodyCompatFilterMode.All: return BodyCompatFilterMode.CompatibleOnly;
      case BodyCompatFilterMode.CompatibleOnly: return BodyCompatFilterMode.HideIncompatible;
      case BodyCompatFilterMode.HideIncompatible: return BodyCompatFilterMode.All;
    };
    return BodyCompatFilterMode.All;
  }
}
