// Copyright 2026 The Lithium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "lithium/browser/ui/workspaces/workspace_dialogs.h"

#include <memory>
#include <optional>
#include <utility>

#include "base/functional/bind.h"
#include "base/functional/callback_helpers.h"
#include "base/i18n/number_formatting.h"
#include "base/strings/string_util.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/dialogs/browser_dialogs.h"
#include "chrome/grit/generated_resources.h"
#include "components/strings/grit/components_strings.h"
#include "lithium/browser/ui/workspaces/workspace_controller.h"
#include "lithium/browser/ui/workspaces/workspace_service.h"
#include "ui/base/interaction/element_identifier.h"
#include "ui/base/l10n/l10n_util.h"
#include "ui/base/models/dialog_model.h"

namespace lithium {

namespace {

DEFINE_LOCAL_ELEMENT_IDENTIFIER_VALUE(kNameFieldId);

using NameCallback =
    base::OnceCallback<void(WorkspaceController&, const std::u16string&)>;

// Asks for a name. If the field is left empty, `name` is used.
void ShowNameDialog(BrowserWindowInterface* browser,
                    int title_id,
                    const std::u16string& button_label,
                    const std::u16string& name,
                    NameCallback callback) {
  ui::DialogModel::Builder builder;
  ui::DialogModel* const model = builder.model();
  builder.SetInternalName("LithiumWorkspaceName")
      .SetTitle(l10n_util::GetStringUTF16(title_id))
      .AddOkButton(
          base::BindOnce(
              [](BrowserWindowInterface* browser, ui::DialogModel* model,
                 const std::u16string& default_name, NameCallback callback) {
                std::u16string name(base::TrimWhitespace(
                    model->GetTextfieldByUniqueId(kNameFieldId)->text(),
                    base::TRIM_ALL));
                if (WorkspaceController* const controller =
                        WorkspaceController::From(browser)) {
                  std::move(callback).Run(*controller,
                                          name.empty() ? default_name : name);
                }
              },
              // The dialog cannot outlive the window.
              browser, model, name, std::move(callback)),
          ui::DialogModel::Button::Params().SetLabel(button_label))
      .AddCancelButton(base::DoNothing())
      // The title says what the field is for.
      .AddTextfield(
          kNameFieldId, std::u16string(), name,
          ui::DialogModelTextfield::Params().SetAccessibleName(
              l10n_util::GetStringUTF16(IDS_LITHIUM_WORKSPACE_NAME_FIELD)))
      .SetInitiallyFocusedField(kNameFieldId);
  chrome::ShowBrowserModal(browser, builder.Build());
}

}  // namespace

void ShowNewWorkspaceDialog(BrowserWindowInterface* browser,
                            const std::vector<tabs::TabHandle>& tabs) {
  WorkspaceController* const controller = WorkspaceController::From(browser);
  if (!controller) {
    return;
  }
  // The main workspace is the first one.
  const size_t number = controller->service()->GetWorkspaces().size() + 2;
  ShowNameDialog(
      browser, IDS_LITHIUM_NEW_WORKSPACE_TITLE,
      l10n_util::GetStringUTF16(IDS_LITHIUM_CREATE_WORKSPACE_BUTTON),
      l10n_util::GetStringFUTF16(IDS_LITHIUM_DEFAULT_WORKSPACE_NAME,
                                 base::FormatNumber(number)),
      base::BindOnce(
          [](const std::vector<tabs::TabHandle>& tabs,
             WorkspaceController& controller, const std::u16string& name) {
            const std::string id = controller.service()->Create(name);
            if (tabs.empty()) {
              controller.SwitchTo(id);
            } else {
              controller.MoveTabs(tabs, id);
            }
          },
          tabs));
}

void ShowRenameWorkspaceDialog(BrowserWindowInterface* browser,
                               const std::string& id) {
  WorkspaceController* const controller = WorkspaceController::From(browser);
  const std::optional<Workspace> workspace =
      controller ? controller->service()->GetWorkspace(id) : std::nullopt;
  if (!workspace) {
    return;
  }
  ShowNameDialog(browser, IDS_LITHIUM_RENAME_WORKSPACE_TITLE,
                 l10n_util::GetStringUTF16(IDS_SAVE), workspace->name,
                 base::BindOnce(
                     [](const std::string& id, WorkspaceController& controller,
                        const std::u16string& name) {
                       controller.service()->Rename(id, name);
                     },
                     id));
}

void ShowDeleteWorkspaceDialog(BrowserWindowInterface* browser,
                               const std::string& id) {
  WorkspaceController* const controller = WorkspaceController::From(browser);
  const std::optional<Workspace> workspace =
      controller ? controller->service()->GetWorkspace(id) : std::nullopt;
  if (!workspace) {
    return;
  }
  chrome::ShowBrowserModal(
      browser,
      ui::DialogModel::Builder()
          .SetInternalName("LithiumDeleteWorkspace")
          .SetTitle(l10n_util::GetStringFUTF16(
              IDS_LITHIUM_DELETE_WORKSPACE_TITLE, workspace->name))
          .AddParagraph(ui::DialogModelLabel(IDS_LITHIUM_DELETE_WORKSPACE_BODY))
          .AddOkButton(
              base::BindOnce(
                  [](BrowserWindowInterface* browser, const std::string& id) {
                    if (WorkspaceController* const controller =
                            WorkspaceController::From(browser)) {
                      controller->DeleteWorkspace(id);
                    }
                  },
                  browser, id),
              ui::DialogModel::Button::Params().SetLabel(
                  l10n_util::GetStringUTF16(IDS_LITHIUM_DELETE_BUTTON)))
          .AddCancelButton(base::DoNothing())
          .Build());
}

}  // namespace lithium
