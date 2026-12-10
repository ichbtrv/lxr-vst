import { useRef } from "react"
import { engine, type Slot } from "@/lib/engine"
import { cn } from "@/lib/utils"

const TICKS = 25
const PX_PER_STEP = 3

// One parameter: label, the value as the hardware prints it, and a tick ruler.
// Drag up/down or scroll to change it (Shift for fine steps); click a short list to step through it.
export function Ruler({ slot, value, text }: { slot: Slot; value: number; text: string }) {
  const drag = useRef<{ y: number; acc: number; moved: boolean } | null>(null)
  const span = Math.max(1, slot.max - slot.min)
  const pos = Math.min(1, Math.max(0, (value - slot.min) / span))
  const marker = Math.round(pos * (TICKS - 1))
  const centre = (TICKS - 1) / 2

  const lit = (i: number) => (slot.bipolar ? (i >= centre ? i <= marker : i >= marker) && i !== centre : i <= marker)

  return (
    <div
      title={`${slot.category} ${slot.name}`}
      className="group flex min-w-0 touch-none flex-col gap-1.5 border-l px-3 py-2.5 first:border-l-0 hover:bg-raised/40"
      onPointerDown={(e) => {
        e.currentTarget.setPointerCapture(e.pointerId)
        drag.current = { y: e.clientY, acc: 0, moved: false }
      }}
      onPointerMove={(e) => {
        const d = drag.current
        if (!d) return
        const scale = e.shiftKey ? PX_PER_STEP * 4 : PX_PER_STEP
        d.acc += (d.y - e.clientY) / scale
        d.y = e.clientY
        const steps = Math.trunc(d.acc)
        if (steps !== 0) {
          d.acc -= steps
          d.moved = true
          engine.nudge(slot, slot.discrete ? Math.sign(steps) : steps)
        }
      }}
      onPointerUp={() => {
        const d = drag.current
        drag.current = null
        if (d && !d.moved && slot.discrete) engine.nudge(slot, value >= slot.max ? slot.min - value : 1)
      }}
      onWheel={(e) => engine.nudge(slot, e.deltaY < 0 ? 1 : -1)}
    >
      <div className="flex items-baseline justify-between gap-2">
        <span className="truncate font-mono text-[10px] uppercase tracking-wider text-muted">{slot.name}</span>
        <span className="font-mono text-[10px] text-faint">{slot.short}</span>
      </div>
      <div className="truncate font-mono text-[22px] leading-none tabular-nums font-medium">{text || "—"}</div>
      <div className="flex h-3 items-end justify-between">
        {Array.from({ length: TICKS }, (_, i) => (
          <span
            key={i}
            className={cn(
              "w-px",
              i === marker ? "h-3 w-[2px] bg-foreground" : i % 6 === 0 ? "h-2" : "h-1",
              i !== marker && (lit(i) ? "bg-accent" : "bg-faint"),
            )}
          />
        ))}
      </div>
    </div>
  )
}
