import { useState, useEffect } from 'react'
import { useParams, useNavigate } from 'react-router-dom'
import {
  Box, Card, CardContent, Typography, Grid, Chip,
  Button, Divider, List, ListItem, ListItemText, Alert
} from '@mui/material'
import { ArrowBack, DeleteForever } from '@mui/icons-material'
import axios from 'axios'
import { formatDistanceToNow } from 'date-fns'

export default function DeviceDetailPage() {
  const { guid } = useParams()
  const navigate = useNavigate()
  const [device, setDevice] = useState(null)
  const [loading, setLoading] = useState(true)

  useEffect(() => {
    const fetchDevice = async () => {
      try {
        const response = await axios.get(`/api/devices/${guid}`)
        setDevice(response.data)
      } catch (error) {
        console.error('Failed to fetch device:', error)
      }
      setLoading(false)
    }
    fetchDevice()
  }, [guid])

  const handleSelfDestruct = async () => {
    if (window.confirm('CRITICAL: This will permanently destroy the implant. Continue?')) {
      try {
        await axios.post(`/api/devices/${guid}/self-destruct`)
        alert('Self-destruct initiated')
        navigate('/devices')
      } catch (error) {
        console.error('Self-destruct failed:', error)
      }
    }
  }

  if (loading) {
    return <Box sx={{ textAlign: 'center', mt: 8 }}>
      <Typography className="neon-text">LOADING...</Typography>
    </Box>
  }

  if (!device) {
    return <Box sx={{ textAlign: 'center', mt: 8 }}>
      <Typography sx={{ color: '#ff4444' }}>Device not found</Typography>
      <Button onClick={() => navigate('/devices')} sx={{ mt: 2, color: '#00ff41' }}>
        BACK TO DEVICES
      </Button>
    </Box>
  }

  return (
    <Box sx={{ maxWidth: 1400, mx: 'auto' }}>
      <Button
        startIcon={<ArrowBack />}
        onClick={() => navigate('/devices')}
        sx={{ mb: 3, color: '#00ff41' }}
      >
        BACK TO DEVICES
      </Button>

      <Box sx={{ mb: 4 }}>
        <Typography variant="h4" className="neon-text" sx={{ fontWeight: 700, mb: 1 }}>
          {device.hostname || 'Unknown Device'}
        </Typography>
        <Chip
          label={device.status?.toUpperCase()}
          sx={{
            fontWeight: 600,
            background: device.status === 'connected' ? 'rgba(0, 255, 65, 0.2)' :
                       device.status === 'disconnected' ? 'rgba(255, 170, 0, 0.2)' :
                       'rgba(255, 68, 68, 0.2)',
            color: device.status === 'connected' ? '#00ff41' :
                   device.status === 'disconnected' ? '#ffaa00' : '#ff4444'
          }}
        />
      </Box>

      <Grid container spacing={3}>
        <Grid item xs={12} md={6}>
          <Card className="neon-border" sx={{ background: 'rgba(21, 26, 47, 0.8)' }}>
            <CardContent>
              <Typography variant="h6" sx={{ color: '#00ff41', fontWeight: 600, mb: 2 }}>
                DEVICE INFORMATION
              </Typography>
              <Divider sx={{ borderColor: '#00ff41', mb: 2 }} />
              <List>
                <ListItem>
                  <ListItemText
                    primary={<Typography sx={{ color: '#666' }}>GUID</Typography>}
                    secondary={<Typography sx={{ color: '#00ff41', fontFamily: 'JetBrains Mono', fontSize: '0.85rem' }}>{device.guid}</Typography>}
                  />
                </ListItem>
                <ListItem>
                  <ListItemText
                    primary={<Typography sx={{ color: '#666' }}>IP Address</Typography>}
                    secondary={<Typography sx={{ color: '#00ff41' }}>{device.ip_address || 'N/A'}</Typography>}
                  />
                </ListItem>
                <ListItem>
                  <ListItemText
                    primary={<Typography sx={{ color: '#666' }}>MAC Address</Typography>}
                    secondary={<Typography sx={{ color: '#00ff41', fontFamily: 'JetBrains Mono' }}>{device.mac_address || 'N/A'}</Typography>}
                  />
                </ListItem>
                <ListItem>
                  <ListItemText
                    primary={<Typography sx={{ color: '#666' }}>BIOS Version</Typography>}
                    secondary={<Typography sx={{ color: '#00ff41' }}>{device.bios_version || 'Unknown'}</Typography>}
                  />
                </ListItem>
                <ListItem>
                  <ListItemText
                    primary={<Typography sx={{ color: '#666' }}>Last Beacon</Typography>}
                    secondary={<Typography sx={{ color: '#00ff41' }}>
                      {device.last_beacon ? formatDistanceToNow(new Date(device.last_beacon), { addSuffix: true }) : 'Never'}
                    </Typography>}
                  />
                </ListItem>
              </List>
            </CardContent>
          </Card>
        </Grid>

        <Grid item xs={12} md={6}>
          <Card className="neon-border" sx={{ background: 'rgba(21, 26, 47, 0.8)', mb: 3 }}>
            <CardContent>
              <Typography variant="h6" sx={{ color: '#00ff41', fontWeight: 600, mb: 2 }}>
                QUICK ACTIONS
              </Typography>
              <Divider sx={{ borderColor: '#00ff41', mb: 2 }} />
              <Button
                fullWidth
                variant="outlined"
                onClick={() => navigate(`/commands?device=${guid}`)}
                sx={{
                  mb: 2,
                  color: '#00ff41',
                  borderColor: '#00ff41',
                  '&:hover': {
                    borderColor: '#00ff41',
                    background: 'rgba(0, 255, 65, 0.1)',
                  }
                }}
              >
                SEND COMMAND
              </Button>
            </CardContent>
          </Card>

          <Card sx={{ background: 'rgba(255, 68, 68, 0.1)', border: '1px solid #ff4444' }}>
            <CardContent>
              <Typography variant="h6" sx={{ color: '#ff4444', fontWeight: 600, mb: 2 }}>
                DANGER ZONE
              </Typography>
              <Divider sx={{ borderColor: '#ff4444', mb: 2 }} />
              <Alert severity="error" sx={{ mb: 2 }}>
                Self-destruct will permanently erase the implant and cannot be undone
              </Alert>
              <Button
                fullWidth
                variant="contained"
                startIcon={<DeleteForever />}
                onClick={handleSelfDestruct}
                sx={{
                  background: '#ff4444',
                  color: '#fff',
                  '&:hover': {
                    background: '#cc0000',
                  }
                }}
              >
                INITIATE SELF-DESTRUCT
              </Button>
            </CardContent>
          </Card>
        </Grid>
      </Grid>
    </Box>
  )
}
