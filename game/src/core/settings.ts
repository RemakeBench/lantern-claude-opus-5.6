// Player settings, kept in this browser only.
export type Quality = 'low' | 'medium' | 'high';
export interface Settings { quality: Quality; volume: number; sensitivity: number; invertY: boolean; fov: number; autoLevel: boolean; }
const KEY = 'lantern.settings', DEF: Settings = { quality: 'high', volume: 0.8, sensitivity: 1, invertY: false, fov: 62, autoLevel: true };
export const settings: Settings = { ...DEF };
try { Object.assign(settings, JSON.parse(localStorage.getItem(KEY) || '{}')); } catch { /* first visit or blocked storage */ }
const subs = new Set<() => void>();
export function saveSettings() { try { localStorage.setItem(KEY, JSON.stringify(settings)); } catch { /* storage blocked: settings last for this visit */ } subs.forEach(f => f()); }
export function onSettings(f: () => void) { subs.add(f); f(); }
export function loadCheckpoint(): string | null { try { return localStorage.getItem('lantern.checkpoint'); } catch { return null; } }
export function saveCheckpoint(b: string | null) { try { b ? localStorage.setItem('lantern.checkpoint', b) : localStorage.removeItem('lantern.checkpoint'); } catch { /* storage blocked */ } }
