import AtelierBodyCompat.Types.*
import AtelierBodyCompat.Core.AtelierBodyCompat

@addField(MinimalItemTooltipData)
public let bodyCompatTooltipLine: String;

@addField(MinimalItemTooltipData)
public let bodyCompatStatus: BodyCompatStatus;

@addField(ItemTooltipBottomModule)
private let m_bodyCompatText: wref<inkText>;

@wrapMethod(MinimalItemTooltipData)
public final static func FromInventoryTooltipData(tooltipData: ref<InventoryTooltipData>) -> ref<MinimalItemTooltipData> {
  let result: ref<MinimalItemTooltipData> = wrappedMethod(tooltipData);

  if IsDefined(result) && tooltipData.isVirtualItem {
    let itemID: ItemID = InventoryItemData.GetID(tooltipData.virtualInventoryItemData);
    let tdbid: TweakDBID = ItemID.GetTDBID(itemID);
    let res: BodyCompatResult = AtelierBodyCompat.GetItemStatus(tdbid);
    result.bodyCompatStatus = res.status;
    result.bodyCompatTooltipLine = AtelierBodyCompat.FormatTooltipLine(tdbid);
  };

  return result;
}

@wrapMethod(ItemTooltipBottomModule)
public func Update(data: ref<MinimalItemTooltipData>) -> Void {
  wrappedMethod(data);

  if !IsDefined(this.m_bodyCompatText) {
    let root: ref<inkCompoundWidget> = this.GetRootCompoundWidget();
    let targetParent: ref<inkCompoundWidget> = IsDefined(root) ? root.GetParentWidget() as inkCompoundWidget : null;
    if !IsDefined(targetParent) {
      targetParent = root;
    };
    if IsDefined(targetParent) {
      targetParent.RemoveChildByName(n"bodyCompatTooltipText");
      let label: ref<inkText> = new inkText();
      label.SetName(n"bodyCompatTooltipText");
      label.SetFontFamily("base\\gameplay\\gui\\fonts\\raj\\raj.inkfontfamily");
      label.SetFontSize(34);
      label.SetFontStyle(n"Medium");
      label.SetLetterCase(textLetterCase.OriginalCase);
      label.SetHAlign(inkEHorizontalAlign.Left);
      label.SetWrapping(true, 620.0, textWrappingPolicy.Default);
      label.SetMargin(inkMargin(12.0, 8.0, 12.0, 8.0));
      label.SetFitToContent(true);
      label.SetVisible(false);
      label.Reparent(targetParent);
      this.m_bodyCompatText = label;
    };
  };

  if IsDefined(this.m_bodyCompatText) {
    if IsDefined(data) && data.isVirtualItem && NotEquals(data.bodyCompatTooltipLine, "") {
      this.m_bodyCompatText.SetText(data.bodyCompatTooltipLine);
      switch data.bodyCompatStatus {
        case BodyCompatStatus.Compatible:
          this.m_bodyCompatText.SetTintColor(new HDRColor(0.30, 0.95, 0.45, 1.0));
          break;
        case BodyCompatStatus.Incompatible:
          this.m_bodyCompatText.SetTintColor(new HDRColor(1.0, 0.35, 0.35, 1.0));
          break;
        default:
          this.m_bodyCompatText.SetTintColor(new HDRColor(0.95, 0.85, 0.35, 1.0));
          break;
      };
      this.m_bodyCompatText.SetVisible(true);
    } else {
      this.m_bodyCompatText.SetVisible(false);
    };
  };
}
