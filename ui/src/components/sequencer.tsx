import { useRef, useState } from "react"
import { Button } from "@/components/ui/button"
import { Tooltip } from "@/components/ui/tooltip"
import { engine, type EngineState, type Model, type Slot } from "@/lib/engine"
import { cn } from "@/lib/utils"

const BARS = 4
const FLAM_HITS = [1, 2, 3, 4, 6, 8]
const PX_PER_VELOCITY = 2

export type StepRef = { pattern: number; track: number; step: number }

// The active pattern: one row of 16 steps per track, for the bar being viewed.
export function Sequencer({
  model,
  state,
  track,
  selected,
  onSelectTrack,
  onSelectStep,
}: {
  model: Model
  state: EngineState
  track: number
  selected: StepRef | null
  onSelectTrack: (t: number) => void
  onSelectStep: (s: StepRef) => void
}) {
  const [bar, setBar] = useState(0)
  const pattern = state.pattern ?? 0
  const playBar = state.running ? Math.floor((state.position?.[track] ?? 0) / 16) : -1
  const velocitySlot = model.stepPage.subs[0]?.slots.find((s) => s.slot === 0)

  return (
    <section className="flex flex-col">
      <div className="flex items-center justify-between border-b px-3 py-1.5">
        <div className="flex items-baseline gap-3">
          <span className="text-[13px] font-medium">Steps</span>
          <span className="text-[12px] text-muted">Click on or off · drag a step for velocity · right-click to edit it</span>
        </div>
        <div className="flex items-center gap-1">
          <span className="mr-1 text-[12px] text-muted">Bar</span>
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
            <div key={ti} className={cn("flex items-center gap-2 border-b px-3 py-1", ti === track && "bg-grid")}>
              <Button
                size="icon"
                variant={muted ? "default" : "ghost"}
                className={cn(muted && "border-play text-play")}
                title={muted ? "Unmute" : "Mute"}
                onClick={() => engine.mute(ti, !muted)}
              >
                M
              </Button>
              <RollButton track={ti} />
              <button
                className={cn(
                  "ml-1 flex w-28 items-baseline gap-2 text-left outline-none",
                  ti === track ? "text-foreground" : "text-muted hover:text-foreground",
                )}
                title="Select and play"
                onPointerDown={() => {
                  onSelectTrack(ti)
                  engine.trigger(ti)
                }}
              >
                <span className="w-5 text-[11px] text-muted">{t.short}</span>
                <span className={cn("font-medium", muted && "line-through decoration-play/70")}>{t.name}</span>
              </button>
              <div className="grid flex-1 grid-cols-4 gap-2">
                {[0, 1, 2, 3].map((q) => (
                  <div key={q} className="grid grid-cols-4 gap-1">
                    {[0, 1, 2, 3].map((i) => {
                      const s = q * 4 + i
                      const step = bar * 16 + s
                      return (
                        <StepCell
                          key={s}
                          on={((bits >> s) & 1) === 1}
                          velocity={state.velocity?.[ti]?.[step] ?? 127}
                          hits={FLAM_HITS[state.flam?.[ti]?.[step] ?? 0] ?? 1}
                          playing={step === pos}
                          beyondLength={step >= length}
                          selected={selected?.pattern === pattern && selected.track === ti && selected.step === step}
                          velocitySlot={velocitySlot}
                          onToggle={() => engine.toggleStep(pattern, ti, step)}
                          onSelect={() => onSelectStep({ pattern, track: ti, step })}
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

// Rolls the voice while held, at the Perf page's roll rate.
function RollButton({ track }: { track: number }) {
  const [held, setHeld] = useState(false)
  const release = () => {
    if (!held) return
    setHeld(false)
    engine.roll(track, false)
  }
  return (
    <Tooltip content="Hold to roll this voice. Set the rate on the Perf page.">
      <Button
        size="icon"
        variant={held ? "active" : "ghost"}
        onPointerDown={(e) => {
          e.currentTarget.setPointerCapture(e.pointerId)
          setHeld(true)
          engine.roll(track, true)
        }}
        onPointerUp={release}
        onPointerCancel={release}
        onLostPointerCapture={release}
      >
        R
      </Button>
    </Tooltip>
  )
}

function StepCell({
  on,
  velocity,
  hits,
  playing,
  beyondLength,
  selected,
  velocitySlot,
  onToggle,
  onSelect,
}: {
  on: boolean
  velocity: number
  hits: number
  playing: boolean
  beyondLength: boolean
  selected: boolean
  velocitySlot: Slot | undefined
  onToggle: () => void
  onSelect: () => void
}) {
  const drag = useRef<{ y: number; acc: number; moved: boolean } | null>(null)

  return (
    <button
      className={cn(
        "relative h-6 touch-none rounded-sm border outline-none",
        playing ? (on ? "lit" : "border-play") : on ? "border-foreground" : "border-border hover:border-muted",
        beyondLength && "opacity-30",
        selected && "ring-2 ring-rim ring-offset-2 ring-offset-background",
      )}
      onPointerDown={(e) => {
        if (e.button !== 0) return
        e.currentTarget.setPointerCapture(e.pointerId)
        drag.current = { y: e.clientY, acc: 0, moved: false }
      }}
      onPointerMove={(e) => {
        const d = drag.current
        if (!d || !on || !velocitySlot) return
        d.acc += (d.y - e.clientY) / PX_PER_VELOCITY
        d.y = e.clientY
        const steps = Math.trunc(d.acc)
        if (steps === 0) return
        d.acc -= steps
        if (!d.moved) onSelect()
        d.moved = true
        engine.nudge(velocitySlot, steps)
      }}
      onPointerUp={() => {
        const d = drag.current
        drag.current = null
        if (d && !d.moved) onToggle()
      }}
      onContextMenu={(e) => {
        e.preventDefault()
        onSelect()
      }}
    >
      {on && (
        <span
          className={cn("absolute inset-x-0 bottom-0 rounded-[5px]", playing ? "bg-play" : "bg-foreground")}
          style={{ height: `${Math.max(12, (velocity / 127) * 100)}%` }}
        />
      )}
      {on &&
        Array.from({ length: hits - 1 }, (_, k) => (
          <span key={k} className="absolute inset-y-px w-px bg-background" style={{ left: `${((k + 1) / hits) * 100}%` }} />
        ))}
    </button>
  )
}
