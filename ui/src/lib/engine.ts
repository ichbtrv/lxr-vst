// The plugin's native functions (see plugin/PluginEditor.cpp and plugin/UiBridge.cpp).

export type Slot = {
  page: number
  sub: number
  slot: number
  param: number
  short: string
  category: string
  name: string
  min: number
  max: number
  discrete: boolean
  bipolar: boolean
}
export type SubPage = { sub: number; label: string; slots: Slot[] }
export type Page = { id: string; label: string; page: number; subs: SubPage[] }
export type Track = { name: string; short: string; page: Page }
export type Model = { tracks: Track[]; kitPages: Page[]; stepPage: Page; patterns: number; steps: number }

export type EngineState = {
  ownsEngine: boolean
  card: string
  running?: boolean
  hostPlaying?: boolean
  bpm?: number
  pattern?: number
  pendingPattern?: number
  steps?: number[][] // [track][bar], 16 bits per bar
  position?: number[]
  muted?: boolean[]
  length?: number[]
  kit?: number
  kitNames?: string[]
  velocity?: number[][] // [track][step], active pattern
  flam?: number[][] // [track][step]: 0 off, 1-5 x2 x3 x4 x6 x8
  values?: number[]
  texts?: string[]
}

type Native = (...args: unknown[]) => Promise<unknown>

// Outside the plugin (a plain browser) there is no backend.
const juce = "__JUCE__" in window ? await import("@juce-framework/webview") : null
const native = (name: string): Native => (juce ? juce.getNativeFunction(name) : () => Promise.reject(new Error("no plugin")))

const getModel = native("getModel")
const getState = native("getState")
const act = native("act")

export const inPlugin = juce !== null

export const engine = {
  model: () => getModel() as Promise<Model>,
  state: () => getState() as Promise<EngineState>,
  nudge: (s: Slot, delta: number) => act("nudge", s.page, s.sub, s.slot, delta),
  toggleStep: (pattern: number, track: number, step: number) => act("toggleStep", pattern, track, step),
  selectTrack: (track: number) => act("selectTrack", track),
  trigger: (track: number, velocity = 100) => act("trigger", track, velocity),
  mute: (track: number, muted: boolean) => act("mute", track, muted ? 1 : 0),
  play: (run: boolean) => act("play", run ? 1 : 0),
  selectPattern: (pattern: number) => act("selectPattern", pattern),
  selectStep: (pattern: number, track: number, step: number) => act("selectStep", pattern, track, step),
  roll: (track: number, on: boolean) => act("roll", track, on ? 1 : 0),
  chooseCard: () => act("chooseCard"),
  resetKit: () => act("resetKit"),
  loadKit: (slot: number) => act("loadKit", slot),
  importKit: () => act("importKit"),
  importPattern: () => act("importPattern"),
}
