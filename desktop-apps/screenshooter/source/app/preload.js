const { contextBridge, ipcRenderer } = require('electron');

contextBridge.exposeInMainWorld('shot', {
  onShow: (fn) => ipcRenderer.on('show', (_e, m) => fn(m)),
  onClear: (fn) => ipcRenderer.on('clear', () => fn()),
  ready: (id) => ipcRenderer.send('ready', id),
  done: (id, r) => ipcRenderer.send('done', id, r),
  cancel: () => ipcRenderer.send('cancel'),
  // drawing window
  onImage: (fn) => ipcRenderer.on('image', (_e, m) => fn(m)),
  onCopied: (fn) => ipcRenderer.on('copied', (_e, ok) => fn(ok)),
  editorReady: () => ipcRenderer.send('editor-ready'),
  copy: (dataUrl) => ipcRenderer.send('copy', dataUrl),
  close: () => ipcRenderer.send('editor-close'),
});
