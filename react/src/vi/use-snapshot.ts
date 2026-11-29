import { usePolling } from '@/lib/hooks'
import type { ViSnapshot } from '@/vi/types'

// VI 页面只需要一份综合快照，避免每个卡片各自轮询造成桥接拥塞。
export function useViSnapshot(intervalMs = 600) {
  return usePolling<ViSnapshot>('vi.snapshot', intervalMs)
}
