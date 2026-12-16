// What a parameter does, in a sentence, keyed by menu page, sub page and slot.
// Only parameters whose behaviour is confirmed in the firmware source have one.
const descriptions: Record<string, string> = {
  "11:0:0": "How hard this step hits, 0 to 127. You can also drag a step up or down in the grid.",
  "11:0:1": "The note this step plays.",
  "11:0:2": "The chance, in percent, that this step plays each time the pattern comes round.",
  "11:0:4": "Splits this hit into 2, 3, 4, 6 or 8 evenly spaced hits inside the step.",
  "11:0:5": "Moves this hit earlier or later, in eighths of a step.",
  "11:1:0": "A parameter this step changes when it plays.",
  "11:1:1": "The value the first locked parameter jumps to on this step.",
  "11:1:2": "A second parameter this step changes when it plays.",
  "11:1:3": "The value the second locked parameter jumps to on this step.",
  "10:0:1": "How fast a held roll repeats its voice.",
}

export const describe = (page: number, sub: number, slot: number) => descriptions[`${page}:${sub}:${slot}`]
