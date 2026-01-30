import { useState, useEffect } from 'react'
import { useNavigate } from 'react-router-dom'
import {
  Box, Card, CardContent, Typography, Table, TableBody,
  TableCell, TableContainer, TableHead, TableRow,
  Chip, TextField, InputAdornment, IconButton, Tooltip
} from '@mui/material'
import { Search, Refresh, Visibility } from '@mui/icons-material'
import { useWebSocket } from '../context/WebSocketContext'
import { formatDistanceToNow } from 'date-fns'
import axios from 'axios'

export default function DevicesPage() {
  const navigate = useNavigate()
  const { devices } = useWebSocket()
  const [searchTerm, setSearchTerm] = useState('')
  const [filteredDevices, setFilteredDevices] = useState([])
  const [loading, setLoading] = useState(false)

  useEffect(() => {
    const filtered = devices.filter(device =>
      device.hostname?.toLowerCase().includes(searchTerm.toLowerCase()) ||
      device.ip_address?.includes(searchTerm) ||
      device.guid?.includes(searchTerm) ||
      device.bios_version?.toLowerCase().includes(searchTerm.toLowerCase())
    )
    setFilteredDevices(filtered)
  }, [devices, searchTerm])

  const handleRefresh = async () => {
    setLoading(true)
    try {
      await axios.get('/api/devices')
    } catch (error) {
      console.error('Failed to refresh devices:', error)
    }
    setLoading(false)
  }

  return (
    <Box sx={{ maxWidth: 1600, mx: 'auto' }}>
      <Box sx={{ display: 'flex', justifyContent: 'space-between', alignItems: 'center', mb: 4 }}>
        <Box>
          <Typography variant="h4" className="neon-text" sx={{ fontWeight: 700, mb: 1 }}>
            IMPLANTED DEVICES
          </Typography>
          <Typography variant="body1" sx={{ color: '#666' }}>
            Manage and monitor all firmware-compromised systems
          </Typography>
        </Box>
        <Tooltip title="Refresh">
          <IconButton
            onClick={handleRefresh}
            disabled={loading}
            sx={{
              color: '#00ff41',
              border: '1px solid #00ff41',
              '&:hover': {
                background: 'rgba(0, 255, 65, 0.1)',
              }
            }}
          >
            <Refresh />
          </IconButton>
        </Tooltip>
      </Box>

      <Card className="neon-border" sx={{ background: 'rgba(21, 26, 47, 0.8)', mb: 3 }}>
        <CardContent>
          <TextField
            fullWidth
            placeholder="Search by hostname, IP, GUID, or BIOS version..."
            value={searchTerm}
            onChange={(e) => setSearchTerm(e.target.value)}
            InputProps={{
              startAdornment: (
                <InputAdornment position="start">
                  <Search sx={{ color: '#00ff41' }} />
                </InputAdornment>
              ),
              style: { fontFamily: 'JetBrains Mono' }
            }}
          />
        </CardContent>
      </Card>

      <Card className="neon-border" sx={{ background: 'rgba(21, 26, 47, 0.8)' }}>
        <CardContent sx={{ p: 0 }}>
          <TableContainer>
            <Table>
              <TableHead>
                <TableRow sx={{ background: 'rgba(0, 255, 65, 0.05)' }}>
                  <TableCell sx={{ color: '#00ff41', fontWeight: 700 }}>STATUS</TableCell>
                  <TableCell sx={{ color: '#00ff41', fontWeight: 700 }}>HOSTNAME</TableCell>
                  <TableCell sx={{ color: '#00ff41', fontWeight: 700 }}>IP ADDRESS</TableCell>
                  <TableCell sx={{ color: '#00ff41', fontWeight: 700 }}>MAC ADDRESS</TableCell>
                  <TableCell sx={{ color: '#00ff41', fontWeight: 700 }}>BIOS</TableCell>
                  <TableCell sx={{ color: '#00ff41', fontWeight: 700 }}>LAST BEACON</TableCell>
                  <TableCell sx={{ color: '#00ff41', fontWeight: 700 }}>ACTIONS</TableCell>
                </TableRow>
              </TableHead>
              <TableBody>
                {filteredDevices.map((device) => (
                  <TableRow
                    key={device.guid}
                    sx={{
                      '&:hover': {
                        background: 'rgba(0, 255, 65, 0.05)',
                        cursor: 'pointer',
                      }
                    }}
                    onClick={() => navigate(`/devices/${device.guid}`)}
                  >
                    <TableCell>
                      <Chip
                        label={device.status?.toUpperCase()}
                        size="small"
                        sx={{
                          fontWeight: 600,
                          fontSize: '0.75rem',
                          background: device.status === 'connected' ? 'rgba(0, 255, 65, 0.2)' :
                                     device.status === 'disconnected' ? 'rgba(255, 170, 0, 0.2)' :
                                     'rgba(255, 68, 68, 0.2)',
                          color: device.status === 'connected' ? '#00ff41' :
                                 device.status === 'disconnected' ? '#ffaa00' : '#ff4444'
                        }}
                      />
                    </TableCell>
                    <TableCell sx={{ color: '#00ff41', fontWeight: 600 }}>
                      {device.hostname || 'Unknown'}
                    </TableCell>
                    <TableCell sx={{ color: '#666' }}>{device.ip_address || 'N/A'}</TableCell>
                    <TableCell sx={{ color: '#666', fontFamily: 'JetBrains Mono', fontSize: '0.85rem' }}>
                      {device.mac_address || 'N/A'}
                    </TableCell>
                    <TableCell sx={{ color: '#666', fontSize: '0.85rem' }}>
                      {device.bios_version || 'Unknown'}
                    </TableCell>
                    <TableCell sx={{ color: '#666', fontSize: '0.85rem' }}>
                      {device.last_beacon ? formatDistanceToNow(new Date(device.last_beacon), { addSuffix: true }) : 'Never'}
                    </TableCell>
                    <TableCell>
                      <Tooltip title="View Details">
                        <IconButton
                          size="small"
                          onClick={(e) => {
                            e.stopPropagation()
                            navigate(`/devices/${device.guid}`)
                          }}
                          sx={{ color: '#00ff41' }}
                        >
                          <Visibility />
                        </IconButton>
                      </Tooltip>
                    </TableCell>
                  </TableRow>
                ))}
              </TableBody>
            </Table>
          </TableContainer>
          {filteredDevices.length === 0 && (
            <Box sx={{ textAlign: 'center', py: 8 }}>
              <Typography sx={{ color: '#666', fontSize: '1.1rem' }}>
                {searchTerm ? 'No devices match your search' : 'No devices registered yet'}
              </Typography>
            </Box>
          )}
        </CardContent>
      </Card>
    </Box>
  )
}
