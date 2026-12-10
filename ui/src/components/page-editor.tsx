import { Ruler } from "@/components/ruler"
import { Tabs, TabsContent, TabsList, TabsTrigger } from "@/components/ui/tabs"
import type { EngineState, Page } from "@/lib/engine"

// A firmware menu page: its sub pages as tabs, each with up to eight parameters.
export function PageEditor({ page, state, title }: { page: Page; state: EngineState; title?: React.ReactNode }) {
  return (
    <Tabs defaultValue={String(page.subs[0]?.sub ?? 0)} className="flex min-h-0 flex-col">
      <div className="flex items-stretch border-b">
        {title && <div className="flex items-center gap-1.5 border-r px-3 text-[13px]">{title}</div>}
        <TabsList className="border-b-0">
          {page.subs.map((s) => (
            <TabsTrigger key={s.sub} value={String(s.sub)}>
              {s.label}
            </TabsTrigger>
          ))}
        </TabsList>
      </div>
      {page.subs.map((s) => (
        <TabsContent key={s.sub} value={String(s.sub)} className="grid grid-cols-4">
          {s.slots.map((slot, i) => (
            <div key={slot.slot} className={i >= 4 ? "border-t" : undefined}>
              <Ruler slot={slot} value={state.values?.[slot.param] ?? 0} text={state.texts?.[slot.param] ?? ""} />
            </div>
          ))}
        </TabsContent>
      ))}
    </Tabs>
  )
}
