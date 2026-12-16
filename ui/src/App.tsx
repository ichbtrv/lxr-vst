import { useEffect, useState } from "react"
import { PageEditor } from "@/components/page-editor"
import { Sequencer, type StepRef } from "@/components/sequencer"
import { Button } from "@/components/ui/button"
import {
  DropdownMenu,
  DropdownMenuContent,
  DropdownMenuItem,
  DropdownMenuLabel,
  DropdownMenuSeparator,
  DropdownMenuTrigger,
} from "@/components/ui/dropdown-menu"
import { Tabs, TabsContent, TabsList, TabsTrigger } from "@/components/ui/tabs"
import { engine, inPlugin, type EngineState, type Model } from "@/lib/engine"
import { cn } from "@/lib/utils"

const POLL_MS = 33

function useEngine() {
  const [model, setModel] = useState<Model | null>(null)
  const [state, setState] = useState<EngineState | null>(null)

  useEffect(() => {
    if (!inPlugin) return
    let live = true
    engine.model().then((m) => live && setModel(m))
    const poll = async () => {
      while (live) {
        const started = performance.now()
        try {
          const s = await engine.state()
          if (live) setState(s)
        } catch {
          // The editor is closing.
        }
        await new Promise((r) => setTimeout(r, Math.max(0, POLL_MS - (performance.now() - started))))
      }
    }
    poll()
    return () => {
      live = false
    }
  }, [])

  return { model, state }
}

function Notice({ children }: { children: React.ReactNode }) {
  return <div className="flex h-full items-center justify-center text-[13px] text-muted">{children}</div>
}

function Readout({ label, children, className }: { label: string; children: React.ReactNode; className?: string }) {
  return (
    <div className={cn("flex flex-col justify-center border-l px-4", className)}>
      <span className="text-[11px] text-muted">{label}</span>
      <span className="text-[16px] leading-tight font-medium">{children}</span>
    </div>
  )
}

function PatternPicker({ state, count }: { state: EngineState; count: number }) {
  const active = state.pattern ?? 0
  const pending = state.pendingPattern ?? active
  return (
    <DropdownMenu>
      <DropdownMenuTrigger className="flex flex-col justify-center border-l px-4 text-left outline-none hover:bg-grid">
        <span className="text-[11px] text-muted">Pattern</span>
        <span className="text-[16px] leading-tight font-medium">
          {String(active + 1).padStart(2, "0")}
          {pending !== active && <span className="text-play"> → {String(pending + 1).padStart(2, "0")}</span>}
        </span>
      </DropdownMenuTrigger>
      <DropdownMenuContent align="start" className="p-2">
        <DropdownMenuLabel>Next pattern, switches at the end of the bar</DropdownMenuLabel>
        <div className="grid grid-cols-8 gap-1">
          {Array.from({ length: count }, (_, p) => (
            <Button
              key={p}
              size="icon"
              className="size-7"
              variant={p === active ? "active" : "default"}
              onClick={() => engine.selectPattern(p)}
            >
              {p + 1}
            </Button>
          ))}
        </div>
      </DropdownMenuContent>
    </DropdownMenu>
  )
}

// The 64 kits in memory (a card's project, or imports). Empty slots are dimmed.
function KitPicker({ state }: { state: EngineState }) {
  const kit = state.kit ?? 0
  const names = state.kitNames ?? []
  const label = (k: number) => names[k] && names[k] !== "Empty" ? names[k] : ""
  return (
    <DropdownMenu>
      <DropdownMenuTrigger className="flex flex-col justify-center border-l px-4 text-left outline-none hover:bg-grid">
        <span className="text-[11px] text-muted">Kit</span>
        <span className="max-w-36 truncate text-[16px] leading-tight font-medium">
          {String(kit + 1).padStart(2, "0")} {label(kit)}
        </span>
      </DropdownMenuTrigger>
      <DropdownMenuContent align="end" className="max-h-[480px] overflow-y-auto p-2">
        <DropdownMenuLabel>Play another kit. Unsaved sound edits are dropped, as on the hardware.</DropdownMenuLabel>
        <div className="grid grid-cols-4 gap-1">
          {Array.from({ length: names.length || 64 }, (_, k) => (
            <Button
              key={k}
              variant={k === kit ? "active" : "default"}
              className={cn("h-7 justify-start gap-1.5 px-2.5", !label(k) && "border-border text-muted")}
              onClick={() => engine.loadKit(k)}
            >
              <span className="text-muted">{String(k + 1).padStart(2, "0")}</span>
              <span className="w-16 truncate text-left">{label(k) || "—"}</span>
            </Button>
          ))}
        </div>
      </DropdownMenuContent>
    </DropdownMenu>
  )
}

function CardMenu({ card }: { card: string }) {
  return (
    <DropdownMenu>
      <DropdownMenuTrigger className="flex flex-col justify-center border-l px-4 text-left outline-none hover:bg-grid">
        <span className="text-[11px] text-muted">Card</span>
        <span className="max-w-40 truncate text-[16px] leading-tight font-medium">{card || "Init kit"}</span>
      </DropdownMenuTrigger>
      <DropdownMenuContent align="end">
        <DropdownMenuLabel>{card ? `Card folder: ${card}` : "No card folder"}</DropdownMenuLabel>
        <DropdownMenuSeparator />
        <DropdownMenuItem onSelect={() => engine.chooseCard()}>Load card folder…</DropdownMenuItem>
        <DropdownMenuItem onSelect={() => engine.resetKit()}>Start over with the init kit</DropdownMenuItem>
        <DropdownMenuSeparator />
        <DropdownMenuItem onSelect={() => engine.importKit()}>Import kit into current kit…</DropdownMenuItem>
        <DropdownMenuItem onSelect={() => engine.importPattern()}>Import pattern into active pattern…</DropdownMenuItem>
      </DropdownMenuContent>
    </DropdownMenu>
  )
}

export default function App() {
  const { model, state } = useEngine()
  const [track, setTrack] = useState(0)
  const [selected, setSelected] = useState<StepRef | null>(null)
  const [kitTab, setKitTab] = useState("step")

  if (!inPlugin) return <Notice>Open this page inside Lexy II</Notice>
  if (!state || !model) return <Notice>Starting engine…</Notice>
  if (!state.ownsEngine) return <Notice>Another Lexy II in this session already plays the engine</Notice>

  const selectTrack = (t: number) => {
    setTrack(t)
    engine.selectTrack(t)
  }
  const selectStep = (s: StepRef) => {
    setSelected(s)
    setTrack(s.track)
    setKitTab("step")
    engine.selectStep(s.pattern, s.track, s.step)
  }
  const voice = model.tracks[track]

  return (
    <div className="flex h-full flex-col">
      <header className="flex h-12 shrink-0 items-stretch border-b">
        <div className="flex items-baseline gap-2 self-center px-4">
          <span className="text-[16px] font-semibold tracking-tight">Lexy</span>
          <span className="text-[16px] text-muted">II</span>
        </div>
        <div className="flex-1" />
        <div className="flex items-center gap-3 border-l px-4">
          <span className={cn("size-2 rounded-full", state.running ? "bg-play" : "bg-border")} />
          {state.hostPlaying ? (
            <span className="text-[12px] text-muted">Host transport</span>
          ) : (
            <Button variant={state.running ? "active" : "default"} className="w-16" onClick={() => engine.play(!state.running)}>
              {state.running ? "Stop" : "Play"}
            </Button>
          )}
        </div>
        <Readout label="Tempo">{state.bpm}</Readout>
        <PatternPicker state={state} count={model.patterns} />
        <KitPicker state={state} />
        <CardMenu card={state.card} />
      </header>

      <main className="flex min-h-0 flex-1 flex-col">
        <Sequencer
          model={model}
          state={state}
          track={track}
          selected={selected}
          onSelectTrack={selectTrack}
          onSelectStep={selectStep}
        />

        <div className="grid min-h-0 flex-1 grid-cols-[3fr_2fr]">
          <div className="border-r">
            <PageEditor
              key={track}
              page={voice.page}
              state={state}
              title={
                <>
                  <span className="font-semibold">{voice.name}</span>
                  <span className="text-muted">Sound</span>
                </>
              }
            />
          </div>
          <Tabs value={kitTab} onValueChange={setKitTab} className="flex min-h-0 flex-col">
            <TabsList>
              <TabsTrigger value="step">Step</TabsTrigger>
              {model.kitPages.map((p) => (
                <TabsTrigger key={p.id} value={p.id}>
                  {p.label}
                </TabsTrigger>
              ))}
            </TabsList>
            <TabsContent value="step" className="min-h-0">
              {selected ? (
                <PageEditor
                  key={`${selected.pattern}-${selected.track}-${selected.step}`}
                  page={model.stepPage}
                  state={state}
                  title={
                    <>
                      <span className="font-semibold">Step {(selected.step % 16) + 1}</span>
                      <span className="text-muted">
                        Bar {Math.floor(selected.step / 16) + 1} · {model.tracks[selected.track]?.short}
                      </span>
                    </>
                  }
                />
              ) : (
                <div className="flex h-40 items-center justify-center px-6 text-center text-[13px] text-muted">
                  Right-click a step to set its velocity, flam, timing, chance and locks.
                </div>
              )}
            </TabsContent>
            {model.kitPages.map((p) => (
              <TabsContent key={p.id} value={p.id} className="min-h-0">
                <PageEditor page={p} state={state} />
              </TabsContent>
            ))}
          </Tabs>
        </div>
      </main>
    </div>
  )
}
