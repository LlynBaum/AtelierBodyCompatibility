module AtelierBodyCompat.Core

import AtelierBodyCompat.Types.*
import AtelierBodyCompat.Config.AtelierBodyCompatConfig

public class AtelierBodyCompat {

  public static func SyncConfig() -> ref<AtelierBodyCompatConfig> {
    let config: ref<AtelierBodyCompatConfig> = AtelierBodyCompatConfig.Get();
    if AtelierBodyCompatNative.IsAvailable() {
      AtelierBodyCompatNative.SetActiveBodyOverride(
        BodyCompatHelpers.BodyOptionToCName(config.activeBodyOverride)
      );
    };
    return config;
  }

  public static func GetActiveBodyDisplayName() -> String {
    let config: ref<AtelierBodyCompatConfig> = AtelierBodyCompat.SyncConfig();
    if AtelierBodyCompatNative.IsAvailable() {
      return AtelierBodyCompatNative.GetActiveBodyDisplayName();
    };
    return NameToString(BodyCompatHelpers.BodyOptionToCName(config.activeBodyOverride));
  }

  public static func GetItemStatus(id: TweakDBID) -> BodyCompatResult {
    let config: ref<AtelierBodyCompatConfig> = AtelierBodyCompat.SyncConfig();
    let res: BodyCompatResult;
    res.status = BodyCompatStatus.Unknown;
    res.confidence = 3;
    res.tfStatus = BodyCompatTfStatus.None;
    res.isUniversal = false;
    res.supportedBodies = "";
    res.reason = "Scanner plugin not loaded";

    if !AtelierBodyCompatNative.IsAvailable() {
      return res;
    };

    let rawStatus: Int32 = AtelierBodyCompatNative.GetItemStatusRaw(id);
    if rawStatus == 1 {
      res.status = BodyCompatStatus.Compatible;
    } else if rawStatus == 2 {
      res.status = BodyCompatStatus.Incompatible;
    } else {
      res.status = BodyCompatStatus.Unknown;
    };

    res.confidence = AtelierBodyCompatNative.GetItemConfidence(id);

    let rawTf: Int32 = AtelierBodyCompatNative.GetItemTfStatusRaw(id);
    if rawTf == 1 {
      res.tfStatus = BodyCompatTfStatus.Compatible;
    } else if rawTf == 2 {
      res.tfStatus = BodyCompatTfStatus.Warning;
    } else if rawTf == 3 {
      res.tfStatus = BodyCompatTfStatus.Unknown;
    } else {
      res.tfStatus = BodyCompatTfStatus.None;
    };

    res.isUniversal = AtelierBodyCompatNative.IsItemUniversal(id);
    res.supportedBodies = AtelierBodyCompatNative.GetItemSupportedBodies(id);
    res.reason = AtelierBodyCompatNative.GetItemReason(id);

    if res.isUniversal && !config.treatUniversalAsCompatible && Equals(res.supportedBodies, "") {
      res.status = BodyCompatStatus.Unknown;
    };

    return res;
  }

  public static func FormatTooltipLine(id: TweakDBID) -> String {
    let config: ref<AtelierBodyCompatConfig> = AtelierBodyCompat.SyncConfig();
    if !config.enabled || !AtelierBodyCompatNative.IsAvailable() {
      return "";
    };

    let res: BodyCompatResult = AtelierBodyCompat.GetItemStatus(id);
    let activeBodyName: String = AtelierBodyCompatNative.GetActiveBodyDisplayName();
    let line: String = "";

    switch res.status {
      case BodyCompatStatus.Compatible:
        if res.isUniversal && Equals(res.supportedBodies, "") {
          line = "Body: Compatible (Universal)";
        } else if NotEquals(res.supportedBodies, "") {
          line = s"Body: Compatible (\(activeBodyName)) - Supported: \(res.supportedBodies)";
        } else {
          line = s"Body: Compatible (\(activeBodyName))";
        };
        break;
      case BodyCompatStatus.Incompatible:
        if NotEquals(res.supportedBodies, "") {
          line = s"Body: Incompatible (\(activeBodyName)) - Requires: \(res.supportedBodies)";
        } else {
          line = s"Body: Incompatible (\(activeBodyName))";
        };
        break;
      default:
        line = s"Body: Unknown (\(activeBodyName)) - No body metadata detected";
        break;
    };

    if config.showTfWarnings && Equals(res.tfStatus, BodyCompatTfStatus.Warning) {
      line = s"\(line)\nFeet: Toggleable Feet warning (heels/TF item on non-TF body)";
    };

    return line;
  }
}
