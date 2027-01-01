// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <Preferences.h>
#include <atomic>
#include "history.h"

// The control task hands off one write only after the motor has gone idle.
// Never wait for flash or a web client while controlling a load.
static Preferences storage;
static History history;
static Recorder recorder;
static TaskHandle_t writer;
static Record pending;
static std::atomic<bool> saving{false}, storageError{false};
static portMUX_TYPE logLock = portMUX_INITIALIZER_UNLOCKED;

static void saveTask(void*) {
  for (;;) {
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    char key[12]; snprintf(key,sizeof key,"r%u",unsigned(pending.id % History::capacity));
    if (storage.putBytes(key,&pending,sizeof pending) != sizeof pending) storageError = true;
    saving = false;
  }
}
static void openLog() {
  if (!storage.begin("argano-log-v1",false)) { storageError = true; return; }
  for (unsigned i=0;i<History::capacity;++i) {
    char key[12]; snprintf(key,sizeof key,"r%u",i);
    Record r;
    if (storage.isKey(key) && storage.getBytes(key,&r,sizeof r) == sizeof r) history.restore(i,r);
  }
  if (xTaskCreatePinnedToCore(saveTask,"history",4096,nullptr,1,&writer,0) != pdPASS) storageError = true;
}
static void logTick(const Machine& m, const Status& s, uint32_t ms) {
  static unsigned dirty = 0;
  static uint32_t lastEnabled = 0;
  Record r;
  if (recorder.observe(s,m.core.fault,ms,r)) {
    portENTER_CRITICAL(&logLock); history.append(r); portEXIT_CRITICAL(&logLock);
    if (dirty < History::capacity) ++dirty;
    else storageError = true;
  }
  const bool enabled = m.core.active() || m.isEasing() || m.drive.wantsPump();
  if (enabled) lastEnabled = ms;
  if (!dirty || !writer || saving || !storageWindow(enabled,ms-lastEnabled,m.core.feedback.axisState)) return;
  if (history.get(dirty-1,pending)) {
    --dirty; saving = true; xTaskNotifyGive(writer);
  }
}
