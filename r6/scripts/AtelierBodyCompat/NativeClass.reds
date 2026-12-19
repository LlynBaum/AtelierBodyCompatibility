// Global-namespace native RTTI class registered by AtelierBodyCompat.dll (RED4ext)
public native class AtelierBodyCompatNative extends IScriptable {
  public static native func IsAvailable() -> Bool;
  public static native func GetActiveBody() -> CName;
  public static native func GetActiveBodyDisplayName() -> String;
  public static native func HasToggleableFeet() -> Bool;
  public static native func SetActiveBodyOverride(bodyId: CName) -> Void;
  public static native func GetItemStatusRaw(tweakId: TweakDBID) -> Int32;
  public static native func GetItemConfidence(tweakId: TweakDBID) -> Int32;
  public static native func GetItemTfStatusRaw(tweakId: TweakDBID) -> Int32;
  public static native func IsItemUniversal(tweakId: TweakDBID) -> Bool;
  public static native func GetItemSupportedBodies(tweakId: TweakDBID) -> String;
  public static native func GetItemReason(tweakId: TweakDBID) -> String;
  public static native func Rescan() -> Void;
}
