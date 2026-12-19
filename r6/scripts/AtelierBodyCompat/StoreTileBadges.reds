import AtelierBodyCompat.Types.*
import AtelierBodyCompat.Config.AtelierBodyCompatConfig
import AtelierBodyCompat.Core.AtelierBodyCompat

@addField(InventoryItemDisplayController)
private let bodyCompatBadge: wref<inkFlex>;

@addField(InventoryItemDisplayController)
private let bodyCompatBadgeBg: wref<inkRectangle>;

@addField(InventoryItemDisplayController)
private let bodyCompatBadgeBorder: wref<inkBorder>;

@addField(InventoryItemDisplayController)
private let bodyCompatBadgeLabel: wref<inkText>;

@wrapMethod(InventoryItemDisplayController)
protected cb func OnInitialize() -> Bool {
  wrappedMethod();
  this.CreateBodyCompatBadge();
}

@wrapMethod(InventoryItemDisplayController)
protected func RefreshUI() -> Void {
  wrappedMethod();
  this.RefreshBodyCompatBadge();
}

@addMethod(InventoryItemDisplayController)
private final func CreateBodyCompatBadge() -> Void {
  let container: ref<inkCompoundWidget> = this.GetRootCompoundWidget();
  if !IsDefined(container) {
    return;
  };

  container.RemoveChildByName(n"bodyCompatBadge");

  let badge: ref<inkFlex> = new inkFlex();
  badge.SetName(n"bodyCompatBadge");
  badge.SetAnchor(inkEAnchor.TopRight);
  badge.SetAnchorPoint(Vector2(1.0, 0.0));
  badge.SetHAlign(inkEHorizontalAlign.Right);
  badge.SetVAlign(inkEVerticalAlign.Top);
  badge.SetMargin(inkMargin(0.0, 14.0, 18.0, 0.0));
  badge.SetFitToContent(true);
  badge.SetVisible(false);
  badge.Reparent(container);

  let bg: ref<inkRectangle> = new inkRectangle();
  bg.SetName(n"bodyCompatBadgeBg");
  bg.SetHAlign(inkEHorizontalAlign.Fill);
  bg.SetVAlign(inkEVerticalAlign.Fill);
  bg.SetOpacity(0.95);
  bg.SetTintColor(new HDRColor(0.05, 0.05, 0.07, 1.0));
  bg.Reparent(badge);

  let border: ref<inkBorder> = new inkBorder();
  border.SetName(n"bodyCompatBadgeBorder");
  border.SetHAlign(inkEHorizontalAlign.Fill);
  border.SetVAlign(inkEVerticalAlign.Fill);
  border.SetThickness(2.0);
  border.SetOpacity(0.95);
  border.SetTintColor(new HDRColor(0.8, 0.8, 0.8, 1.0));
  border.Reparent(badge);

  let label: ref<inkText> = new inkText();
  label.SetName(n"bodyCompatBadgeLabel");
  label.SetHAlign(inkEHorizontalAlign.Center);
  label.SetVAlign(inkEVerticalAlign.Center);
  label.SetMargin(inkMargin(12.0, 4.0, 12.0, 4.0));
  label.SetFontFamily("base\\gameplay\\gui\\fonts\\raj\\raj.inkfontfamily");
  label.SetFontSize(34);
  label.SetFontStyle(n"Bold");
  label.SetLetterCase(textLetterCase.UpperCase);
  label.SetFitToContent(true);
  label.SetText("?");
  label.Reparent(badge);

  this.bodyCompatBadge = badge;
  this.bodyCompatBadgeBg = bg;
  this.bodyCompatBadgeBorder = border;
  this.bodyCompatBadgeLabel = label;
}

@addMethod(InventoryItemDisplayController)
private final func RefreshBodyCompatBadge() -> Void {
  if !IsDefined(this.bodyCompatBadge) {
    this.CreateBodyCompatBadge();
  };
  if !IsDefined(this.bodyCompatBadge) {
    return;
  };

  let data: ref<gameItemData> = InventoryItemData.GetGameItemData(this.m_itemData);
  if !IsDefined(data) || !data.isVirtualItem {
    this.bodyCompatBadge.SetVisible(false);
    return;
  };

  let config: ref<AtelierBodyCompatConfig> = AtelierBodyCompatConfig.Get();
  if !config.enabled {
    this.bodyCompatBadge.SetVisible(false);
    return;
  };

  let itemID: ItemID = data.GetID();
  let tdbid: TweakDBID = ItemID.GetTDBID(itemID);
  let res: BodyCompatResult = AtelierBodyCompat.GetItemStatus(tdbid);
  let hasTfWarn: Bool = config.showTfWarnings && Equals(res.tfStatus, BodyCompatTfStatus.Warning);

  // Apply store filter dimming when configured in Mod Settings
  let rootWidget: wref<inkWidget> = this.GetRootWidget();
  if IsDefined(rootWidget) {
    let dimmed: Bool = false;
    if Equals(config.defaultStoreFilter, BodyCompatFilterMode.CompatibleOnly) {
      dimmed = NotEquals(res.status, BodyCompatStatus.Compatible);
    } else if Equals(config.defaultStoreFilter, BodyCompatFilterMode.HideIncompatible) {
      dimmed = Equals(res.status, BodyCompatStatus.Incompatible);
    };
    rootWidget.SetOpacity(dimmed ? 0.18 : 1.0);
  };

  switch res.status {
    case BodyCompatStatus.Compatible:
      this.bodyCompatBadgeBg.SetTintColor(new HDRColor(0.03, 0.22, 0.08, 1.0));
      this.bodyCompatBadgeBorder.SetTintColor(new HDRColor(0.30, 1.0, 0.45, 1.0));
      this.bodyCompatBadgeLabel.SetTintColor(new HDRColor(0.45, 1.0, 0.55, 1.0));
      this.bodyCompatBadgeLabel.SetText(hasTfWarn ? "OK!" : "OK");
      this.bodyCompatBadge.SetVisible(true);
      break;
    case BodyCompatStatus.Incompatible:
      this.bodyCompatBadgeBg.SetTintColor(new HDRColor(0.32, 0.03, 0.05, 1.0));
      this.bodyCompatBadgeBorder.SetTintColor(new HDRColor(1.0, 0.28, 0.28, 1.0));
      this.bodyCompatBadgeLabel.SetTintColor(new HDRColor(1.0, 0.85, 0.85, 1.0));
      this.bodyCompatBadgeLabel.SetText("NO");
      this.bodyCompatBadge.SetVisible(true);
      break;
    default:
      if !config.showUnknownBadges && !hasTfWarn {
        this.bodyCompatBadge.SetVisible(false);
        return;
      };
      if hasTfWarn {
        this.bodyCompatBadgeBg.SetTintColor(new HDRColor(0.34, 0.20, 0.02, 1.0));
        this.bodyCompatBadgeBorder.SetTintColor(new HDRColor(1.0, 0.78, 0.18, 1.0));
        this.bodyCompatBadgeLabel.SetTintColor(new HDRColor(1.0, 0.92, 0.55, 1.0));
        this.bodyCompatBadgeLabel.SetText("TF?");
      } else {
        this.bodyCompatBadgeBg.SetTintColor(new HDRColor(0.10, 0.10, 0.14, 1.0));
        this.bodyCompatBadgeBorder.SetTintColor(new HDRColor(0.95, 0.85, 0.35, 1.0));
        this.bodyCompatBadgeLabel.SetTintColor(new HDRColor(1.0, 0.92, 0.45, 1.0));
        this.bodyCompatBadgeLabel.SetText("?");
      };
      this.bodyCompatBadge.SetVisible(true);
      break;
  };
}
