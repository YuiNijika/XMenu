import type { ReactNode } from 'react'
import { Badge } from '@/components/ui/badge'
import { cn } from 'cn'
import type { ViVector } from '@/vi/types'

export function Field({
  label,
  hint,
  children,
  className,
}: {
  label: string
  hint?: string
  children: ReactNode
  className?: string
}) {
  return (
    <div className={cn('flex min-w-0 flex-col gap-1.5', className)}>
      <div className="text-xs font-medium text-muted-foreground">{label}</div>
      {children}
      {hint ? <div className="text-[11px] leading-relaxed text-muted-foreground/80">{hint}</div> : null}
    </div>
  )
}

export function NumberField({
  label,
  value,
  onChange,
  step = 1,
  hint,
  className,
}: {
  label: string
  value: string
  onChange: (value: string) => void
  step?: number
  hint?: string
  className?: string
}) {
  return (
    <Field label={label} hint={hint} className={className}>
      <input
        type="number"
        step={step}
        value={value}
        onChange={(event) => onChange(event.currentTarget.value)}
        className="h-8 w-full rounded-lg border border-input bg-transparent px-2.5 text-sm outline-none transition-colors focus-visible:border-ring focus-visible:ring-3 focus-visible:ring-ring/50 dark:bg-input/30"
      />
    </Field>
  )
}

export function ValueRow({ label, value }: { label: string; value: ReactNode }) {
  return (
    <div className="flex items-start justify-between gap-3 border-b border-border/40 py-2 text-sm last:border-0">
      <span className="shrink-0 text-muted-foreground">{label}</span>
      <span className="min-w-0 break-all text-right font-medium">{value}</span>
    </div>
  )
}

export function StatusBadge({ ok, children }: { ok: boolean; children: ReactNode }) {
  return (
    <Badge variant={ok ? 'secondary' : 'outline'} className={ok ? 'text-success' : 'text-warning'}>
      {children}
    </Badge>
  )
}

export function formatVector(value: ViVector | null | undefined, digits = 1): string {
  if (!value) return '—'
  return `${value.x.toFixed(digits)}, ${value.y.toFixed(digits)}, ${value.z.toFixed(digits)}`
}

export function formatClock(hour: number, minute: number, second: number): string {
  return [hour, minute, second].map((part) => String(part).padStart(2, '0')).join(':')
}
