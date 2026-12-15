#ifndef RESTOREBACKUPACTION_H
#define RESTOREBACKUPACTION_H

#include <string>
#include "core/Action.h"
#include "ui/screens/AppContext.h"

// Runs when the user confirms "Restore backup?" (D4). It only asks: Application owns the
// FileManager, copies the backup back and loads every manager again (screens never touch files).
class RestoreBackupAction : public Action {
private:
    AppContext& context;

public:
    explicit RestoreBackupAction(AppContext& appContext) : context(appContext) {}

    void execute() override { context.requestRestore(); }
    std::string label() const override { return "Restore backup"; }
};

#endif
