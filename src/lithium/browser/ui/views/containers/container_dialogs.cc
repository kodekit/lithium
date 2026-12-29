// Copyright 2026 The Lithium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "lithium/browser/ui/containers/container_dialogs.h"

#include <algorithm>
#include <array>
#include <iterator>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "base/functional/bind.h"
#include "base/functional/callback_helpers.h"
#include "base/memory/raw_ptr.h"
#include "base/memory/weak_ptr.h"
#include "base/strings/string_util.h"
#include "base/strings/utf_string_conversions.h"
#include "base/task/sequenced_task_runner.h"
#include "brave/browser/ui/containers/containers_icon_generator.h"
#include "brave/components/containers/core/browser/containers_settings_handler.h"
#include "brave/components/containers/core/browser/default_containers_list.h"
#include "brave/components/containers/core/browser/prefs.h"
#include "brave/components/containers/core/mojom/containers.mojom.h"
#include "chrome/app/vector_icons/vector_icons.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/dialogs/browser_dialogs.h"
#include "chrome/grit/generated_resources.h"
#include "components/prefs/pref_service.h"
#include "components/strings/grit/components_strings.h"
#include "components/tab_groups/tab_group_color.h"
#include "components/vector_icons/vector_icons.h"
#include "lithium/browser/ui/views/containers/choice_row.h"
#include "lithium/browser/ui/views/containers/container_icon.h"
#include "ui/base/l10n/l10n_util.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/base/models/dialog_model.h"
#include "ui/base/models/dialog_model_host.h"
#include "ui/base/ui_base_types.h"
#include "ui/color/color_id.h"
#include "ui/gfx/geometry/insets.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/views/bubble/bubble_dialog_model_host.h"
#include "ui/views/controls/button/image_button.h"
#include "ui/views/controls/button/image_button_factory.h"
#include "ui/views/controls/image_view.h"
#include "ui/views/controls/label.h"
#include "ui/views/controls/scroll_view.h"
#include "ui/views/controls/textfield/textfield.h"
#include "ui/views/controls/textfield/textfield_controller.h"
#include "ui/views/layout/box_layout_view.h"
#include "ui/views/style/typography.h"

namespace lithium {

namespace {

using containers::mojom::Container;
using containers::mojom::ContainerPtr;
using containers::mojom::Icon;

constexpr int kMaxListHeight = 320;

DEFINE_LOCAL_ELEMENT_IDENTIFIER_VALUE(kOkButtonId);
DEFINE_LOCAL_ELEMENT_IDENTIFIER_VALUE(kNameFieldId);

// Opens another dialog of this file once the current one is gone, so that
// there is never more than one modal dialog on a window.
class DialogSequence : public base::RefCounted<DialogSequence> {
 public:
  using ShowDialog = base::OnceCallback<void(BrowserWindowInterface*)>;

  explicit DialogSequence(BrowserWindowInterface* browser)
      : browser_(browser->GetWeakPtr()) {}

  void SetNext(ShowDialog next) { next_ = std::move(next); }

  // Bound as the "dialog is destroyed" callback of a dialog.
  void OnDialogDestroyed() {
    if (!next_) {
      return;
    }
    base::SequencedTaskRunner::GetCurrentDefault()->PostTask(
        FROM_HERE,
        base::BindOnce(
            [](base::WeakPtr<BrowserWindowInterface> browser, ShowDialog next) {
              if (browser && !browser->IsDeleteScheduled()) {
                std::move(next).Run(browser.get());
              }
            },
            browser_, std::move(next_)));
  }

 private:
  friend class base::RefCounted<DialogSequence>;
  ~DialogSequence() = default;

  const base::WeakPtr<BrowserWindowInterface> browser_;
  ShowDialog next_;
};

std::u16string GetColorName(SkColor color) {
  using tab_groups::TabGroupColorId;
  TabGroupColorId id = TabGroupColorId::kGrey;
  switch (color) {
    case containers::kContainerBlue:
      id = TabGroupColorId::kBlue;
      break;
    case containers::kContainerRed:
      id = TabGroupColorId::kRed;
      break;
    case containers::kContainerGreen:
      id = TabGroupColorId::kGreen;
      break;
    case containers::kContainerPurple:
      id = TabGroupColorId::kPurple;
      break;
    case containers::kContainerOrange:
      id = TabGroupColorId::kOrange;
      break;
    case containers::kContainerCyan:
      id = TabGroupColorId::kCyan;
      break;
    case containers::kContainerPink:
      id = TabGroupColorId::kPink;
      break;
    case containers::kContainerYellow:
      id = TabGroupColorId::kYellow;
      break;
  }
  return tab_groups::GetTabGroupColorLabelMap().at(id);
}

// Containers can have a color that is no longer offered.
size_t GetClosestColor(SkColor color) {
  const auto distance = [color](SkColor other) {
    const int red = SkColorGetR(color) - SkColorGetR(other);
    const int green = SkColorGetG(color) - SkColorGetG(other);
    const int blue = SkColorGetB(color) - SkColorGetB(other);
    return red * red + green * green + blue * blue;
  };
  return std::distance(
      std::begin(containers::kContainerColors),
      std::ranges::min_element(containers::kContainerColors, {}, distance));
}

std::u16string GetIconName(Icon icon) {
  switch (icon) {
    case Icon::kPersonal:
      return l10n_util::GetStringUTF16(IDS_LITHIUM_CONTAINER_ICON_PERSONAL);
    case Icon::kWork:
      return l10n_util::GetStringUTF16(IDS_LITHIUM_CONTAINER_ICON_WORK);
    case Icon::kShopping:
      return l10n_util::GetStringUTF16(IDS_LITHIUM_CONTAINER_ICON_SHOPPING);
    case Icon::kSocial:
      return l10n_util::GetStringUTF16(IDS_LITHIUM_CONTAINER_ICON_SOCIAL);
    case Icon::kEvents:
      return l10n_util::GetStringUTF16(IDS_LITHIUM_CONTAINER_ICON_EVENTS);
    case Icon::kBanking:
      return l10n_util::GetStringUTF16(IDS_LITHIUM_CONTAINER_ICON_BANKING);
    case Icon::kStar:
      return l10n_util::GetStringUTF16(IDS_LITHIUM_CONTAINER_ICON_STAR);
    case Icon::kTravel:
      return l10n_util::GetStringUTF16(IDS_LITHIUM_CONTAINER_ICON_TRAVEL);
    case Icon::kSchool:
      return l10n_util::GetStringUTF16(IDS_LITHIUM_CONTAINER_ICON_SCHOOL);
    case Icon::kPrivate:
      return l10n_util::GetStringUTF16(IDS_LITHIUM_CONTAINER_ICON_PRIVATE);
    case Icon::kMessaging:
      return l10n_util::GetStringUTF16(IDS_LITHIUM_CONTAINER_ICON_MESSAGING);
  }
}

// The fields of the add and edit dialogs.
class ContainerForm : public views::BoxLayoutView,
                      public views::TextfieldController {
  METADATA_HEADER(ContainerForm, views::BoxLayoutView)

 public:
  using ValidityCallback = base::RepeatingCallback<void(bool)>;

  ContainerForm(ContainerPtr container, ValidityCallback on_validity_changed)
      : container_(std::move(container)),
        on_validity_changed_(std::move(on_validity_changed)) {
    SetOrientation(views::BoxLayout::Orientation::kVertical);
    SetCrossAxisAlignment(views::BoxLayout::CrossAxisAlignment::kStretch);
    SetBetweenChildSpacing(8);

    AddLabel(IDS_LITHIUM_CONTAINER_NAME_LABEL);
    name_ = AddChildView(std::make_unique<views::Textfield>());
    name_->SetText(base::UTF8ToUTF16(container_->name));
    name_->SelectAll(false);
    name_->GetViewAccessibility().SetName(
        l10n_util::GetStringUTF16(IDS_LITHIUM_CONTAINER_NAME_LABEL));
    name_->SetController(this);

    AddLabel(IDS_LITHIUM_CONTAINER_COLOR_LABEL);
    std::vector<ChoiceRow::Choice> colors;
    for (SkColor color : containers::kContainerColors) {
      colors.push_back({.name = GetColorName(color), .color = color});
    }
    const size_t selected_color =
        GetClosestColor(container_->background_color);
    color_row_ = AddChildView(std::make_unique<ChoiceRow>(
        l10n_util::GetStringUTF16(IDS_LITHIUM_CONTAINER_COLOR_LABEL), colors,
        selected_color));

    AddLabel(IDS_LITHIUM_CONTAINER_ICON_LABEL);
    std::vector<ChoiceRow::Choice> icons;
    size_t selected_icon = 0;
    for (int i = static_cast<int>(Icon::kMinValue);
         i <= static_cast<int>(Icon::kMaxValue); ++i) {
      const Icon icon = static_cast<Icon>(i);
      if (icon == container_->icon) {
        selected_icon = icons.size();
      }
      icons.push_back({.name = GetIconName(icon),
                       .icon = &containers::GetVectorIconFromIconType(icon)});
    }
    icon_row_ = AddChildView(std::make_unique<ChoiceRow>(
        l10n_util::GetStringUTF16(IDS_LITHIUM_CONTAINER_ICON_LABEL), icons,
        selected_icon));
  }
  ContainerForm(const ContainerForm&) = delete;
  ContainerForm& operator=(const ContainerForm&) = delete;
  ~ContainerForm() override = default;

  views::Textfield* name_field() { return name_; }

  // The container as described by the form.
  ContainerPtr GetContainer() const {
    ContainerPtr result = container_.Clone();
    result->name = base::UTF16ToUTF8(
        base::TrimWhitespace(name_->GetText(), base::TRIM_ALL));
    result->background_color =
        containers::kContainerColors[color_row_->selected()];
    result->icon = static_cast<Icon>(static_cast<int>(Icon::kMinValue) +
                                     static_cast<int>(icon_row_->selected()));
    return result;
  }

  bool IsValid() const {
    return !containers::ContainersSettingsHandler::
                ValidateEditableContainerProperties(GetContainer())
                    .has_value();
  }

  // views::TextfieldController:
  void ContentsChanged(views::Textfield* sender,
                       const std::u16string& new_contents) override {
    on_validity_changed_.Run(IsValid());
  }

 private:
  void AddLabel(int message_id) {
    AddChildView(std::make_unique<views::Label>(
                     l10n_util::GetStringUTF16(message_id),
                     views::style::CONTEXT_LABEL, views::style::STYLE_PRIMARY))
        ->SetHorizontalAlignment(gfx::ALIGN_LEFT);
  }

  const ContainerPtr container_;
  const ValidityCallback on_validity_changed_;
  raw_ptr<views::Textfield> name_ = nullptr;
  raw_ptr<ChoiceRow> color_row_ = nullptr;
  raw_ptr<ChoiceRow> icon_row_ = nullptr;
};

BEGIN_METADATA(ContainerForm)
END_METADATA

// Adds a container, or changes it if `container` has an id already.
void ShowEditDialog(ContainerPtr container, BrowserWindowInterface* browser) {
  auto sequence = base::MakeRefCounted<DialogSequence>(browser);
  sequence->SetNext(base::BindOnce(&ShowManageContainersDialog));

  const bool is_new = container->id.empty();
  PrefService* const prefs = browser->GetProfile()->GetPrefs();
  ui::DialogModel::Builder builder;
  ui::DialogModel* const model = builder.model();

  auto form = std::make_unique<ContainerForm>(
      std::move(container),
      // The model owns the form, so it is there whenever the form is.
      base::BindRepeating(
          [](ui::DialogModel* model, bool valid) {
            model->SetButtonEnabled(model->GetButtonByUniqueId(kOkButtonId),
                                    valid);
          },
          model));
  ContainerForm* const form_ptr = form.get();
  views::Textfield* const name_field = form->name_field();
  const bool valid = form->IsValid();

  builder.SetInternalName("LithiumEditContainer")
      .SetTitle(
          l10n_util::GetStringUTF16(is_new ? IDS_LITHIUM_ADD_CONTAINER_TITLE
                                           : IDS_LITHIUM_EDIT_CONTAINER_TITLE))
      .AddOkButton(
          base::BindOnce(
              [](PrefService* prefs, ContainerForm* form) {
                ContainerPtr edited = form->GetContainer();
                containers::ContainersSettingsHandler handler(prefs);
                if (edited->id.empty()) {
                  handler.AddContainer(std::move(edited), base::DoNothing());
                } else {
                  handler.UpdateContainer(std::move(edited), base::DoNothing());
                }
              },
              prefs, base::Unretained(form_ptr)),
          ui::DialogModel::Button::Params()
              .SetId(kOkButtonId)
              .SetLabel(l10n_util::GetStringUTF16(IDS_SAVE))
              .SetEnabled(valid))
      .AddCancelButton(base::DoNothing())
      .AddCustomField(
          std::make_unique<views::BubbleDialogModelHost::CustomView>(
              std::move(form),
              views::BubbleDialogModelHost::FieldType::kControl, name_field),
          kNameFieldId)
      .SetInitiallyFocusedField(kNameFieldId)
      .SetDialogDestroyingCallback(
          base::BindOnce(&DialogSequence::OnDialogDestroyed, sequence));
  chrome::ShowBrowserModal(browser, builder.Build());
}

void ShowDeleteDialog(ContainerPtr container, BrowserWindowInterface* browser) {
  auto sequence = base::MakeRefCounted<DialogSequence>(browser);
  sequence->SetNext(base::BindOnce(&ShowManageContainersDialog));

  chrome::ShowBrowserModal(
      browser,
      ui::DialogModel::Builder()
          .SetInternalName("LithiumDeleteContainer")
          .SetTitle(
              l10n_util::GetStringFUTF16(IDS_LITHIUM_DELETE_CONTAINER_TITLE,
                                         base::UTF8ToUTF16(container->name)))
          .AddParagraph(ui::DialogModelLabel(IDS_LITHIUM_DELETE_CONTAINER_BODY))
          .AddOkButton(
              base::BindOnce(
                  [](PrefService* prefs, const std::string& id) {
                    containers::ContainersSettingsHandler(prefs)
                        .RemoveContainer(id, base::DoNothing());
                  },
                  browser->GetProfile()->GetPrefs(), container->id),
              ui::DialogModel::Button::Params().SetLabel(
                  l10n_util::GetStringUTF16(IDS_LITHIUM_DELETE_BUTTON)))
          .AddCancelButton(base::DoNothing())
          .SetDialogDestroyingCallback(
              base::BindOnce(&DialogSequence::OnDialogDestroyed, sequence))
          .Build());
}

ContainerPtr CreateNewContainer(size_t existing_count) {
  // Vary the color, so that new containers are easy to tell apart.
  return Container::New(
      std::string(), std::string(), Icon::kDefault,
      containers::kContainerColors[existing_count %
                                   std::size(containers::kContainerColors)]);
}

std::unique_ptr<views::View> CreateListRow(
    const ContainerPtr& container,
    base::RepeatingCallback<void(DialogSequence::ShowDialog)> go_to) {
  const std::u16string name = base::UTF8ToUTF16(container->name);
  auto row = std::make_unique<views::BoxLayoutView>();
  row->SetCrossAxisAlignment(views::BoxLayout::CrossAxisAlignment::kCenter);
  row->SetBetweenChildSpacing(8);

  row->AddChildView(
      std::make_unique<views::ImageView>(GetContainerIcon(*container)));

  auto* const label = row->AddChildView(std::make_unique<views::Label>(
      name, views::style::CONTEXT_DIALOG_BODY_TEXT));
  label->SetHorizontalAlignment(gfx::ALIGN_LEFT);
  row->SetFlexForView(label, 1);

  auto add_button = [&](const gfx::VectorIcon& icon, int tooltip_id,
                        void (*show)(ContainerPtr, BrowserWindowInterface*)) {
    auto* const button =
        row->AddChildView(views::CreateVectorImageButtonWithNativeTheme(
            base::BindRepeating(
                [](base::RepeatingCallback<void(DialogSequence::ShowDialog)>
                       go_to,
                   const ContainerPtr& container,
                   void (*show)(ContainerPtr, BrowserWindowInterface*)) {
                  go_to.Run(base::BindOnce(show, container.Clone()));
                },
                go_to, container.Clone(), show),
            icon, 16));
    const std::u16string tooltip = l10n_util::GetStringFUTF16(tooltip_id, name);
    button->SetTooltipText(tooltip);
    button->GetViewAccessibility().SetName(tooltip);
  };
  add_button(vector_icons::kEditIcon, IDS_LITHIUM_EDIT_CONTAINER_TOOLTIP,
             &ShowEditDialog);
  add_button(kDeleteIcon, IDS_LITHIUM_DELETE_CONTAINER_TOOLTIP,
             &ShowDeleteDialog);
  return row;
}

}  // namespace

void ShowManageContainersDialog(BrowserWindowInterface* browser) {
  auto sequence = base::MakeRefCounted<DialogSequence>(browser);
  const std::vector<ContainerPtr> containers =
      containers::GetContainersFromPrefs(*browser->GetProfile()->GetPrefs());

  ui::DialogModel::Builder builder;
  // Closes the list and shows another dialog in its place.
  auto go_to = base::BindRepeating(
      [](scoped_refptr<DialogSequence> sequence, ui::DialogModel* model,
         DialogSequence::ShowDialog next) {
        sequence->SetNext(std::move(next));
        model->host()->Close();
      },
      sequence, builder.model());

  auto list = std::make_unique<views::BoxLayoutView>();
  list->SetOrientation(views::BoxLayout::Orientation::kVertical);
  list->SetCrossAxisAlignment(views::BoxLayout::CrossAxisAlignment::kStretch);
  list->SetBetweenChildSpacing(4);
  for (const ContainerPtr& container : containers) {
    list->AddChildView(CreateListRow(container, go_to));
  }
  if (containers.empty()) {
    list->AddChildView(std::make_unique<views::Label>(
        l10n_util::GetStringUTF16(IDS_LITHIUM_CONTAINERS_EMPTY),
        views::style::CONTEXT_DIALOG_BODY_TEXT, views::style::STYLE_SECONDARY));
  }
  auto scroll_view = std::make_unique<views::ScrollView>();
  scroll_view->SetHorizontalScrollBarMode(
      views::ScrollView::ScrollBarMode::kDisabled);
  // Text is only sharp on an opaque layer.
  scroll_view->SetBackgroundColor(ui::kColorDialogBackground);
  scroll_view->ClipHeightTo(0, kMaxListHeight);
  scroll_view->SetContents(std::move(list));

  builder.SetInternalName("LithiumContainers")
      .SetTitle(l10n_util::GetStringUTF16(IDS_LITHIUM_CONTAINERS_TITLE))
      .AddParagraph(ui::DialogModelLabel(IDS_LITHIUM_CONTAINERS_DESCRIPTION)
                        .set_is_secondary())
      .AddCustomField(
          std::make_unique<views::BubbleDialogModelHost::CustomView>(
              std::move(scroll_view),
              views::BubbleDialogModelHost::FieldType::kControl))
      .AddOkButton(base::DoNothing(),
                   ui::DialogModel::Button::Params().SetLabel(
                       l10n_util::GetStringUTF16(IDS_DONE)))
      .AddExtraButton(
          base::BindRepeating(
              [](base::RepeatingCallback<void(DialogSequence::ShowDialog)>
                     go_to,
                 size_t count, const ui::Event&) {
                go_to.Run(
                    base::BindOnce(&ShowEditDialog, CreateNewContainer(count)));
              },
              go_to, containers.size()),
          ui::DialogModel::Button::Params().SetLabel(
              l10n_util::GetStringUTF16(IDS_LITHIUM_ADD_CONTAINER_BUTTON)))
      .SetDialogDestroyingCallback(
          base::BindOnce(&DialogSequence::OnDialogDestroyed, sequence));
  chrome::ShowBrowserModal(browser, builder.Build());
}

}  // namespace lithium
