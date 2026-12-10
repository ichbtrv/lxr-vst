import { useState } from "react"
import { Button } from "@/components/ui/button"
import { engine, type EngineState, type Model } from "@/lib/engine"
import { cn } from "@/lib/utils"

const BARS = 4

// The active pattern: one row of 16 steps per track, for the bar being viewed.
export function Sequencer({
  model,
  state,
  track,
  onSelectTrack,
}: {
  model: Model
  state: EngineState
  track: number
  onSelectTrack: (t: number) => void
}) {
  const [bar, setBar] = useState(0)
  const pattern = state.pattern ?? 0
  const playBar = state.running ? Math.floor((state.position?.[track] ?? 0) / 16) : -1

  return (
    <section className="flex flex-col">
      <div className="flex items-center justify-between border-b px-3 py-1.5">
        <span className="font-mono text-[10px] uppercase tracking-wider text-muted">Steps</span>
        <div className="flex items-center gap-1">
          <span className="mr-1 font-mono text-[10px] uppercase tracking-wider text-muted">Bar</span>
          {Array.from({ length: BARS }, (_, b) => (
            <Button key={b} size="icon" variant={b === bar ? "active" : "default"} onClick={() => setBar(b)} className="relative">
              {b + 1}
              {b === playBar && <span className="absolute -bottom-px left-1 right-1 h-[2px] bg-play" />}
            </Button>
          ))}
        </div>
      </div>
      <div className="flex flex-col">
        {model.tracks.map((t, ti) => {
          const bits = state.steps?.[ti]?.[bar] ?? 0
          const muted = state.muted?.[ti] ?? false
          const length = state.length?.[ti] ?? 16
          const pos = state.running ? (state.position?.[ti] ?? -1) : -1
          return (
            <div key={ti} className={cn("flex items-center gap-3 border-b px-3 py-1", ti === track && "bg-raised/60")}>
              <Button
                size="icon"
                variant={muted ? "default" : "ghost"}
                className={cn(muted && "text-play border-play/60")}
                title={muted ? "Unmute" : "Mute"}
                onClick={() => engine.mute(ti, !muted)}
              >
                M
              </Button>
              <button
                className={cn(
                  "flex w-28 items-baseline gap-2 text-left outline-none",
                  ti === track ? "text-foreground" : "text-muted hover:text-foreground",
                )}
                title="Select and play"
                onPointerDown={() => {
                  onSelectTrack(ti)
                  engine.trigger(ti)
                }}
              >
                <span className="w-5 font-mono text-[10px] text-faint">{t.short}</span>
                <span className={cn("font-medium", muted && "line-through decoration-play/70")}>{t.name}</span>
              </button>
              <div className="grid flex-1 grid-cols-4 gap-2">
                {[0, 1, 2, 3].map((q) => (
                  <div key={q} className="grid grid-cols-4 gap-1">
                    {[0, 1, 2, 3].map((i) => {
                      const s = q * 4 + i
                      const step = bar * 16 + s
                      const on = (bits >> s) & 1
                      return (
                        <button
                          key={s}
                          className={cn(
                            "h-6 rounded-sm border outline-none",
                            on ? "border-accent bg-accent" : "border-border bg-panel hover:border-border-strong",
                            step >= length && "opacity-30",
                            step === pos && "ring-2 ring-play ring-offset-1 ring-offset-background",
                          )}
                          onPointerDown={() => engine.toggleStep(pattern, ti, step)}
                        />
                      )
                    })}
                  </div>
                ))}
              </div>
            </div>
          )
        })}
      </div>
    </section>
  )
}
