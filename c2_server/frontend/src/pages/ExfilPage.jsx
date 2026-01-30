import { Box, Typography } from '@mui/material'

export default function ExfilPage() {
  return (
    <Box sx={{ textAlign: 'center', mt: 8 }}>
      <Typography variant="h4" className="neon-text">EXFILTRATED DATA</Typography>
      <Typography sx={{ color: '#666', mt: 2 }}>Data exfiltration viewer - Coming soon</Typography>
    </Box>
  )
}
