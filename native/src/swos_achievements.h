#pragma once
#include <memory>
#include <rex/ui/overlay/achievement_notification.h>
#include <rex/ppc/context.h>
namespace rex { class Runtime; }
namespace rex::ui { class ImGuiDialog; class ImGuiDrawer; }
void SwosInitializeAchievements(rex::Runtime*, bool developer_session=false);
void SwosShutdownAchievements();
std::unique_ptr<rex::ui::ImGuiDialog> SwosCreateAchievementPump(rex::ui::ImGuiDrawer*);
std::unique_ptr<rex::ui::AchievementNotificationDialog> SwosWrapAchievementNotification(
 rex::ui::ImGuiDrawer*, std::unique_ptr<rex::ui::AchievementNotificationDialog>);
void SwosAchievementContentOpen(PPCRegister&, PPCRegister&);
void SwosTestAchievements(rex::Runtime&);
